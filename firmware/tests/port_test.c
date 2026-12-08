#include "pd_port.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static int enabled, interlock=1, cc=-1, tx_count;
static uint8_t irq_a;
static bool available, tx_debug;
static pd_message_t incoming;
static uint16_t last_header;
static uint32_t last_words[7];
int gpio_set_level(int pin,int v) {(void)pin;enabled=v;return 0;}
int gpio_get_level(int pin) {(void)pin;return interlock;}
esp_err_t fusb_init(fusb_t *f) {f->dev=f;return 0;}
esp_err_t fusb_source(fusb_t *f,bool on,int line) {(void)f;(void)on;(void)line;return 0;}
esp_err_t fusb_cc(fusb_t *f,int *out) {(void)f;*out=cc;return 0;}
esp_err_t fusb_reset_pd(fusb_t *f) {(void)f;return 0;}
esp_err_t fusb_read(fusb_t *f,uint8_t r,uint8_t *v) {(void)f;*v=r==0x3e?irq_a:0;if(r==0x3e)irq_a=0;return 0;}
esp_err_t fusb_send(fusb_t *f,uint16_t h,const uint32_t *w,size_t n,bool debug) {
  (void)f;last_header=h;tx_debug=debug;tx_count++;if(n)memcpy(last_words,w,n*4);return 0;
}
esp_err_t fusb_receive(fusb_t *f,pd_message_t *m,bool *have) {
  (void)f;*have=available;if(available)*m=incoming;available=false;return 0;
}
static void ack(pd_port_t *p,dfuk_t *k,uint32_t t) {irq_a=4;pd_port_poll(p,k,t);}
static void request(pd_port_t *p,dfuk_t *k,uint32_t t,uint32_t rdo,unsigned id) {
  incoming=(pd_message_t){.header=0x1002|(id<<9),.token=0xe0,.count=1,.words={rdo}};
  available=true;pd_port_poll(p,k,t);
}
int main(void) {
  pd_port_t p;dfuk_t k;dfuk_init(&k,0,false,false);
  interlock=0;assert(pd_port_init(&p,0)==ESP_ERR_INVALID_STATE);assert(!enabled);
  interlock=1;assert(pd_port_init(&p,0)==0);
  cc=0;pd_port_poll(&p,&k,20);pd_port_poll(&p,&k,160);assert(enabled && p.attached);
  pd_port_poll(&p,&k,310);assert(p.tx==TX_CAPS && last_words[0]==((100u<<10)|50));
  ack(&p,&k,312);request(&p,&k,314,0x10000000|(50<<10)|50,0);assert(p.tx==TX_ACCEPT && !p.ready);
  ack(&p,&k,316);assert(p.tx==TX_NONE && p.transitioning && !p.ready);
  pd_port_poll(&p,&k,345);assert(p.tx==TX_NONE && !p.ready);
  pd_port_poll(&p,&k,346);assert(p.tx==TX_READY && !p.ready);
  ack(&p,&k,348);assert(p.ready && p.tx==TX_NONE);
  assert(pd_port_send_action(&p,DFUK_QUERY,350));assert(tx_debug && last_words[0]==DFUK_APPLE_QUERY);
  assert(((last_header>>9)&7)==0);ack(&p,&k,352);
  assert(pd_port_send_action(&p,DFUK_REBOOT,354));assert(((last_header>>9)&7)==1);ack(&p,&k,356);
  assert(p.ids[0]==3 && p.ids[1]==2); // SOP and debug have separate message IDs
  int before=tx_count;request(&p,&k,358,0x10000000|(50<<10)|50,0);assert(tx_count==before); // duplicate RX
  request(&p,&k,360,0x10000000|(90<<10)|90,1);assert((last_header&31)==4 && !p.ready);ack(&p,&k,362);
  interlock=0;pd_port_poll(&p,&k,364);assert(p.fault && !enabled);

  interlock=1;cc=1;assert(pd_port_init(&p,400)==0);
  pd_port_poll(&p,&k,420);pd_port_poll(&p,&k,560);pd_port_poll(&p,&k,710);ack(&p,&k,712);
  irq_a=1;pd_port_poll(&p,&k,714);assert(!enabled && p.recovering);
  pd_port_poll(&p,&k,1463);assert(!enabled);
  pd_port_poll(&p,&k,1464);assert(enabled && !p.ready);
  cc=-1;pd_port_poll(&p,&k,1484);pd_port_poll(&p,&k,1504);assert(!p.attached && !enabled);
  puts("PD policy: interlock, orientations, request limits, TX sequencing, IDs, duplicates, hard reset and detach tests passed.");
}
