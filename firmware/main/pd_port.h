#pragma once
#include "fusb302.h"
typedef enum { TX_NONE, TX_CAPS, TX_ACCEPT, TX_READY, TX_OTHER, TX_DEBUG, TX_SOFT_ACCEPT } tx_kind_t;
typedef struct {
  fusb_t phy;
  bool attached, ready, source_on, fault, transitioning;
  int cc, candidate, rx_id[3];
  uint8_t ids[2];
  uint32_t candidate_at, last_cc, power_at, last_caps, tx_at, recover_at, transition_at;
  bool recovering;
  tx_kind_t tx;
  unsigned caps_attempts, hard_resets;
} pd_port_t;
esp_err_t pd_port_init(pd_port_t *p, uint32_t now);
void pd_port_poll(pd_port_t *p, dfuk_t *key, uint32_t now);
bool pd_port_send_action(pd_port_t *p, dfuk_action_t action, uint32_t now);
void pd_port_stop(pd_port_t *p);
