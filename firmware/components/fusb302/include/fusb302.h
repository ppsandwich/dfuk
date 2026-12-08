#pragma once
#include "driver/i2c_master.h"
#include "dfuk_core.h"
typedef struct { i2c_master_bus_handle_t bus; i2c_master_dev_handle_t dev; uint8_t switches; } fusb_t;
typedef struct { uint16_t header; uint8_t token; size_t count; uint32_t words[7]; } pd_message_t;
esp_err_t fusb_init(fusb_t *f);
esp_err_t fusb_write(fusb_t *f, uint8_t reg, uint8_t value);
esp_err_t fusb_read(fusb_t *f, uint8_t reg, uint8_t *value);
esp_err_t fusb_source(fusb_t *f, bool enabled, int cc);
esp_err_t fusb_cc(fusb_t *f, int *cc);
esp_err_t fusb_send(fusb_t *f, uint16_t header, const uint32_t *words, size_t count, bool debug);
esp_err_t fusb_receive(fusb_t *f, pd_message_t *message, bool *available);
esp_err_t fusb_reset_pd(fusb_t *f);
