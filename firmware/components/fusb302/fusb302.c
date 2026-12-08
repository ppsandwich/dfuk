// Register sequencing informed by the MIT-licensed Chromium/Reclaimer/Asahi
// FUSB302 driver. See THIRD_PARTY_NOTICES.txt. No VBUS switching is done here.
#include "fusb302.h"
#include "esp_rom_sys.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#define TRY(x) do { esp_err_t e = (x); if (e != ESP_OK) return e; } while (0)
esp_err_t fusb_write(fusb_t *f, uint8_t r, uint8_t v) {
  uint8_t b[] = {r,v}; return i2c_master_transmit(f->dev,b,2,25);
}
static esp_err_t read_bytes(fusb_t *f, uint8_t r, uint8_t *b, size_t n) {
  return i2c_master_transmit_receive(f->dev,&r,1,b,n,25);
}
esp_err_t fusb_read(fusb_t *f, uint8_t r, uint8_t *v) { return read_bytes(f,r,v,1); }
esp_err_t fusb_reset_pd(fusb_t *f) {
  TRY(fusb_write(f,0x0c,2));
  TRY(fusb_write(f,0x07,0x64)); // receive SOP' and SOP'' Debug; flush RX
  TRY(fusb_write(f,0x07,0x60));
  return fusb_write(f,0x06,0x44); // default-current Rp; flush TX
}
esp_err_t fusb_source(fusb_t *f, bool on, int cc) {
  f->switches = on ? (0xc0 | (cc >= 0 ? (4 << cc) : 0)) : 0;
  TRY(fusb_write(f,0x02,f->switches));
  // Source/DFP, auto GoodCRC. Per FUSB302, GoodCRC SPECREV field is 00.
  return fusb_write(f,0x03,on && cc >= 0 ? 0x94 | (1 << cc) : 0);
}
esp_err_t fusb_init(fusb_t *f) {
  i2c_master_bus_config_t b = {.i2c_port=0,.sda_io_num=1,.scl_io_num=0,
    .clk_source=I2C_CLK_SRC_DEFAULT,.glitch_ignore_cnt=7,.flags.enable_internal_pullup=true};
  TRY(i2c_new_master_bus(&b,&f->bus));
  i2c_device_config_t d = {.dev_addr_length=I2C_ADDR_BIT_LEN_7,.device_address=0x22,.scl_speed_hz=400000};
  TRY(i2c_master_bus_add_device(f->bus,&d,&f->dev));
  uint8_t id; TRY(fusb_read(f,0x01,&id));
  if ((id & 0xf0) != 0x90) return ESP_ERR_NOT_SUPPORTED;
  TRY(fusb_write(f,0x0c,1)); vTaskDelay(pdMS_TO_TICKS(2));
  TRY(fusb_write(f,0x0b,0x0f));
  TRY(fusb_write(f,0x08,0)); // manual source attachment, no dual-role toggle
  TRY(fusb_write(f,0x09,7)); // three hardware retries, no automatic hard reset
  TRY(fusb_write(f,0x0a,0)); TRY(fusb_write(f,0x0e,0)); TRY(fusb_write(f,0x0f,0));
  TRY(fusb_reset_pd(f));
  return fusb_source(f,false,-1);
}
esp_err_t fusb_cc(fusb_t *f, int *cc) {
  bool rd[2] = {false,false};
  for (int i=0;i<2;i++) {
    TRY(fusb_write(f,0x02,0xc0 | (4 << i)));
    TRY(fusb_write(f,0x04,38)); // 1.6 V: open versus termination
    esp_rom_delay_us(250);
    uint8_t s; TRY(fusb_read(f,0x40,&s));
    if (!(s & 0x20)) {
      TRY(fusb_write(f,0x04,4)); // 0.2 V: Rd versus Ra
      esp_rom_delay_us(250); TRY(fusb_read(f,0x40,&s)); rd[i] = !!(s & 0x20);
    }
  }
  TRY(fusb_write(f,0x02,f->switches));
  TRY(fusb_write(f,0x04,38));
  *cc = rd[0] == rd[1] ? -1 : rd[0] ? 0 : 1; // reject debug/audio accessory termination
  return ESP_OK;
}
esp_err_t fusb_send(fusb_t *f, uint16_t h, const uint32_t *w, size_t n, bool debug) {
  uint8_t bytes[40]; size_t size = dfuk_encode_packet(bytes,h,w,n,debug);
  if (!size) return ESP_ERR_INVALID_ARG;
  return i2c_master_transmit(f->dev,bytes,size,25);
}
esp_err_t fusb_receive(fusb_t *f, pd_message_t *m, bool *available) {
  uint8_t s; *available = false; TRY(fusb_read(f,0x41,&s));
  if (s & 0x20) return ESP_OK;
  uint8_t prefix[3],body[32]; TRY(read_bytes(f,0x43,prefix,3));
  m->token = prefix[0] & 0xe0;
  m->header = prefix[1] | ((uint16_t)prefix[2]<<8);
  m->count = (m->header>>12)&7;
  TRY(read_bytes(f,0x43,body,m->count*4+4)); // always consume CRC, even on unknown SOP
  for(size_t i=0;i<m->count;i++) {
    m->words[i]=0;
    for(unsigned j=0;j<4;j++) m->words[i] |= (uint32_t)body[i*4+j] << (j*8);
  }
  *available = true; return ESP_OK;
}
