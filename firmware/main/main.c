#include "pd_port.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "esp_task_wdt.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
static uint32_t now_ms(void) { return esp_timer_get_time()/1000; }
static bool save_latch(nvs_handle_t nvs, bool value) {
  return nvs_set_u8(nvs,"spent",value)==ESP_OK && nvs_commit(nvs)==ESP_OK;
}
void app_main(void) {
  // UART0 RX is the source enable: unlike UART0 TX it emits no ROM boot logs.
  gpio_set_level(GPIO_NUM_20,0); gpio_set_direction(GPIO_NUM_20,GPIO_MODE_OUTPUT);
  gpio_set_level(GPIO_NUM_3,0); gpio_set_direction(GPIO_NUM_3,GPIO_MODE_OUTPUT);
  gpio_config_t input={.pin_bit_mask=(1ULL<<21),.mode=GPIO_MODE_INPUT,.pull_down_en=GPIO_PULLDOWN_ENABLE};
  gpio_config(&input);
  gpio_set_direction(GPIO_NUM_9,GPIO_MODE_INPUT); gpio_pullup_en(GPIO_NUM_9);
  vTaskDelay(pdMS_TO_TICKS(200));
  nvs_handle_t nvs=0; uint8_t spent=0; bool persistence=false;
  // Do not silently erase NVS on an error: that could clear a previously spent latch.
  if(nvs_flash_init()==ESP_OK && nvs_open("dfuk",NVS_READWRITE,&nvs)==ESP_OK) {
    esp_err_t e=nvs_get_u8(nvs,"spent",&spent);
    persistence=e==ESP_OK || e==ESP_ERR_NVS_NOT_FOUND;
  }
  dfuk_t key; dfuk_init(&key,now_ms(),spent!=0,!gpio_get_level(GPIO_NUM_9));
  pd_port_t port={0};
  if(!persistence || key.maintenance || pd_port_init(&port,now_ms())!=ESP_OK) {
    dfuk_fault(&key); pd_port_stop(&port);
    ESP_LOGE("dfuk","Inert: check adapter interlock, FUSB302 and NVS. Hold SET on reconnect to reflash.");
  }
  esp_task_wdt_add(NULL);
  dfuk_state_t last=(dfuk_state_t)-1;
  for(;;) {
    uint32_t now=now_ms();
    if(key.state!=DFUK_FAULT) pd_port_poll(&port,&key,now);
    if(port.fault) dfuk_fault(&key);
    dfuk_action_t action=dfuk_tick(&key,now,port.attached,port.ready && port.tx==TX_NONE,!port.fault);
    if(action==DFUK_CLEAR_LATCH) {
      if(!save_latch(nvs,false)) { dfuk_fault(&key); pd_port_stop(&port); }
    } else if(action!=DFUK_NONE) {
      if(action==DFUK_REBOOT && !save_latch(nvs,true)) { dfuk_fault(&key); pd_port_stop(&port); }
      else if(!pd_port_send_action(&port,action,now)) { dfuk_fault(&key); pd_port_stop(&port); }
    }
    if(last!=key.state) { last=key.state; ESP_LOGI("dfuk","state=%s; spent=%d",dfuk_state_name(last),key.spent); }
    gpio_set_level(GPIO_NUM_3,0);
    esp_task_wdt_reset(); vTaskDelay(pdMS_TO_TICKS(2));
  }
}
