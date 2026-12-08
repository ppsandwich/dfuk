#include "pd_port.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include <string.h>
#define SOURCE_EN GPIO_NUM_20
#define ADAPTER_OK GPIO_NUM_21
#define TAG "pd"
#define CHECK(x) do { if ((x) != ESP_OK) { pd_port_stop(p); return; } } while (0)
static void power(pd_port_t *p, bool on, uint32_t now) {
  gpio_set_level(SOURCE_EN,on); p->source_on=on; p->power_at=now;
}
void pd_port_stop(pd_port_t *p) {
  gpio_set_level(SOURCE_EN,0); p->source_on=false; p->ready=false; p->fault=true;
  if(p->phy.dev) fusb_source(&p->phy,false,-1);
}
esp_err_t pd_port_init(pd_port_t *p, uint32_t now) {
  memset(p,0,sizeof(*p)); p->cc=p->candidate=-1;
  for(int i=0;i<3;i++) p->rx_id[i]=-1;
  p->power_at=p->candidate_at=now;
  esp_err_t e=fusb_init(&p->phy); if(e != ESP_OK) return e;
  // This signal comes from the external adapter, never from FUSB VBUS sensing.
  if(!gpio_get_level(ADAPTER_OK)) return ESP_ERR_INVALID_STATE;
  return fusb_source(&p->phy,true,-1);
}
static bool send(pd_port_t *p, tx_kind_t kind, unsigned type, const uint32_t *w, size_t n, uint32_t now) {
  if(p->fault || p->tx != TX_NONE || !p->source_on) return false;
  bool debug=kind==TX_DEBUG;
  uint16_t header=type | (1<<6) | (1<<5) | (1<<8) | (p->ids[debug]<<9) | (n<<12);
  if(fusb_send(&p->phy,header,w,n,debug)!=ESP_OK) { pd_port_stop(p); return false; }
  p->tx=kind; p->tx_at=now; return true;
}
bool pd_port_send_action(pd_port_t *p, dfuk_action_t a, uint32_t now) {
  uint32_t w[3]; size_t n=dfuk_vdm_words(a,w);
  return n && p->ready && send(p,TX_DEBUG,15,w,n,now);
}
static void reset_session(pd_port_t *p) {
  p->ready=false; p->transitioning=false; p->tx=TX_NONE; p->ids[0]=p->ids[1]=0;
  p->caps_attempts=0; p->last_caps=0;
  for(int i=0;i<3;i++) p->rx_id[i]=-1;
}
static void receive(pd_port_t *p, dfuk_t *key, pd_message_t *m, uint32_t now) {
  if(m->header & 0x8000) return; // no extended PD messages
  unsigned type=m->header&31, id=(m->header>>9)&7;
  int channel=m->token==0xe0?0:m->token==0x80?1:m->token==0x60?2:-1;
  if(channel<0 || (!m->count && type==1)) return; // GoodCRC handled by FUSB
  if(!m->count && type==13 && channel==0) {
    if(p->tx!=TX_NONE) { pd_port_stop(p); return; }
    reset_session(p); CHECK(fusb_reset_pd(&p->phy));
    send(p,TX_SOFT_ACCEPT,3,NULL,0,now); return;
  }
  if(p->rx_id[channel]==(int)id) return;
  p->rx_id[channel]=id;
  if(channel) {
    if(type==15 && m->count) dfuk_reply(key,now,m->words,m->count,true);
    return;
  }
  if(type==2 && m->count==1) {
    if(p->tx!=TX_NONE) { pd_port_stop(p); return; }
    p->ready=false;
    if(dfuk_valid_request(m->words[0])) send(p,TX_ACCEPT,3,NULL,0,now);
    else send(p,TX_OTHER,4,NULL,0,now);
  } else if(!m->count && type==7) {
    p->last_caps=0;
  } else if(!m->count && (type==8 || type==9 || type==10 || type==11)) {
    if(p->tx==TX_NONE) send(p,TX_OTHER,4,NULL,0,now); // no role swaps
  } else if(type==15 && m->count && (m->words[0]&0x8000) && !(m->words[0]&0xc0)) {
    // Structured VDM NAK; never impersonate an Apple product identity.
    uint32_t nak=(m->words[0]&~0xc0u)|0x80;
    if(p->tx==TX_NONE) send(p,TX_OTHER,15,&nak,1,now);
  }
}
void pd_port_poll(pd_port_t *p, dfuk_t *key, uint32_t now) {
  if(p->fault) return;
  if(now-p->power_at>=120 && !gpio_get_level(ADAPTER_OK)) {
    ESP_LOGE(TAG,"Adapter interlock dropped"); pd_port_stop(p); return;
  }
  uint8_t a,b,irq;
  CHECK(fusb_read(&p->phy,0x3e,&a)); CHECK(fusb_read(&p->phy,0x3f,&b)); CHECK(fusb_read(&p->phy,0x42,&irq));
  (void)b;
  if(a&0x80) { pd_port_stop(p); return; }
  if(a&1) {
    if(++p->hard_resets>2) { pd_port_stop(p); return; }
    reset_session(p); power(p,false,now); p->recovering=true; p->recover_at=now;
    CHECK(fusb_reset_pd(&p->phy)); return;
  }
  if(p->recovering) {
    if(now-p->recover_at<750) return;
    p->recovering=false;
    int cc; CHECK(fusb_cc(&p->phy,&cc));
    if(p->attached && cc==p->cc && gpio_get_level(ADAPTER_OK)) power(p,true,now);
    else {
      p->attached=false; p->cc=p->candidate=-1;
      CHECK(fusb_source(&p->phy,true,-1));
    }
  }
  if(p->tx!=TX_NONE) {
    if((a&0x10) || (irq&2) || now-p->tx_at>100) {
      tx_kind_t failed=p->tx; p->tx=TX_NONE;
      // Source caps may be unanswered on a non-PD sink. Other failures stop this attachment.
      if(failed!=TX_CAPS) { pd_port_stop(p); return; }
    } else if(a&4) {
      tx_kind_t done=p->tx; p->tx=TX_NONE; p->ids[done==TX_DEBUG]=(p->ids[done==TX_DEBUG]+1)&7;
      if(done==TX_ACCEPT) { p->transitioning=true; p->transition_at=now; }
      if(done==TX_READY) { p->ready=true; ESP_LOGI(TAG,"5 V / 500 mA contract ready"); }
      if(done==TX_SOFT_ACCEPT) p->last_caps=0;
    }
  }
  // Meet tSrcTransition even though our sole PDO remains at the existing 5 V.
  if(p->transitioning && now-p->transition_at>=30 && p->tx==TX_NONE) {
    p->transitioning=false; send(p,TX_READY,6,NULL,0,now);
  }
  for(unsigned i=0;i<12;i++) {
    pd_message_t m; bool have; CHECK(fusb_receive(&p->phy,&m,&have));
    if(!have) break;
    receive(p,key,&m,now); if(p->fault) return;
    if(i==11) { pd_port_stop(p); return; } // bounded work; overflow is a fault
  }
  // Avoid changing CC measurement mux while transmitting or while the line is active.
  if(p->tx==TX_NONE && now-p->last_cc>=20) {
    uint8_t status; CHECK(fusb_read(&p->phy,0x40,&status));
    if(!(status&0x40)) {
      int cc; CHECK(fusb_cc(&p->phy,&cc)); p->last_cc=now;
      if(cc!=p->candidate) { p->candidate=cc; p->candidate_at=now; }
      uint32_t debounce=cc<0?20:120;
      if(now-p->candidate_at>=debounce && cc!=p->cc) {
        if(p->attached) {
          power(p,false,now); p->attached=false; p->cc=-1; reset_session(p);
          CHECK(fusb_source(&p->phy,true,-1)); CHECK(fusb_reset_pd(&p->phy));
        }
        // Require safe-zero feedback after discharge before re-enabling VBUS.
        if(cc>=0 && now-p->power_at>=150 && gpio_get_level(ADAPTER_OK)) {
          p->cc=cc; p->attached=true; p->hard_resets=0;
          CHECK(fusb_source(&p->phy,true,cc)); power(p,true,now);
        }
      }
    }
  }
  if(p->attached && p->source_on && !p->transitioning && now-p->power_at>=150 && p->tx==TX_NONE &&
     (!p->ready || p->last_caps==0) && (p->last_caps==0 || now-p->last_caps>=200)) {
    if(p->caps_attempts++>=30) { pd_port_stop(p); return; }
    uint32_t pdo=(100u<<10)|50; // fixed 5 V, default USB current 500 mA
    send(p,TX_CAPS,1,&pdo,1,now); p->last_caps=now;
  }
}
