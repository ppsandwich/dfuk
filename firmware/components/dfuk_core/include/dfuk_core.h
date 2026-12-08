#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define DFUK_APPLE_QUERY 0x05ac8010u
#define DFUK_APPLE_ACTION 0x05ac8012u
#define DFUK_APPLE_QUERY_REPLY 0x05ac8050u
#define DFUK_APPLE_ACTION_REPLY 0x05ac8052u
#define DFUK_BOOT_DELAY_MS 5000u
#define DFUK_REBOOT_DELAY_MS 2000u
#define DFUK_DETACH_REARM_MS 15000u

typedef enum {
  DFUK_WAITING, DFUK_NEGOTIATING, DFUK_PROBING, DFUK_REBOOTING,
  DFUK_DFU_SENT, DFUK_ACKNOWLEDGED, DFUK_UNVERIFIED, DFUK_BLOCKED,
  DFUK_LATCHED, DFUK_FAULT
} dfuk_state_t;
typedef enum { DFUK_NONE, DFUK_QUERY, DFUK_REBOOT, DFUK_DFU, DFUK_CLEAR_LATCH } dfuk_action_t;
typedef struct {
  dfuk_state_t state;
  uint32_t boot_at, since, detached_since;
  bool spent, detached, maintenance, supported;
  unsigned probes;
} dfuk_t;

void dfuk_init(dfuk_t *key, uint32_t now, bool persisted_latch, bool maintenance);
dfuk_action_t dfuk_tick(dfuk_t *key, uint32_t now, bool attached, bool pd_ready, bool adapter_ok);
void dfuk_reply(dfuk_t *key, uint32_t now, const uint32_t *words, size_t count, bool debug_reply);
void dfuk_fault(dfuk_t *key);
const char *dfuk_state_name(dfuk_state_t state);
size_t dfuk_vdm_words(dfuk_action_t action, uint32_t out[3]);
bool dfuk_valid_request(uint32_t rdo); // fixed 5 V, 500 mA, object 1 only
size_t dfuk_encode_packet(uint8_t out[40], uint16_t header, const uint32_t *words, size_t count, bool debug);
