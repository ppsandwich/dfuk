#include "dfuk_core.h"
#include <string.h>

static bool elapsed(uint32_t now, uint32_t then, uint32_t interval) { return now - then >= interval; }
void dfuk_init(dfuk_t *k, uint32_t now, bool latch, bool maintenance) {
  memset(k, 0, sizeof(*k));
  k->boot_at = k->since = now; k->spent = latch; k->maintenance = maintenance;
  k->state = latch ? DFUK_LATCHED : DFUK_WAITING;
}
void dfuk_fault(dfuk_t *k) { k->state = DFUK_FAULT; }

dfuk_action_t dfuk_tick(dfuk_t *k, uint32_t now, bool attached, bool ready, bool adapter_ok) {
  if (k->maintenance || k->state == DFUK_FAULT) return DFUK_NONE;
  if (!adapter_ok) { dfuk_fault(k); return DFUK_NONE; }
  if (!attached) {
    if (!k->detached) { k->detached = true; k->detached_since = now; }
    // A reboot can temporarily remove CC. Do not mistake that for a new target.
    if (elapsed(now, k->detached_since, DFUK_DETACH_REARM_MS)) {
      bool clear = k->spent;
      k->spent = false; k->supported = false; k->probes = 0;
      k->state = DFUK_WAITING;
      if (clear) return DFUK_CLEAR_LATCH;
    }
    if (k->state == DFUK_REBOOTING && elapsed(now, k->since, 12000)) k->state = DFUK_UNVERIFIED;
    if (k->state == DFUK_DFU_SENT && elapsed(now, k->since, 1500)) k->state = DFUK_UNVERIFIED;
    return DFUK_NONE;
  }
  k->detached = false;
  if (!elapsed(now, k->boot_at, DFUK_BOOT_DELAY_MS)) return DFUK_NONE;
  switch (k->state) {
    case DFUK_WAITING:
      k->state = DFUK_NEGOTIATING; k->since = now;
      break;
    case DFUK_NEGOTIATING:
      if (ready) { k->state = DFUK_PROBING; k->since = now; k->probes = 1; return DFUK_QUERY; }
      if (elapsed(now, k->since, 10000)) k->state = DFUK_BLOCKED;
      break;
    case DFUK_PROBING:
      if (k->supported && ready) {
        k->spent = true; k->state = DFUK_REBOOTING; k->since = now;
        // Caller MUST commit the spent latch before dispatching this action.
        return DFUK_REBOOT;
      }
      if (elapsed(now, k->since, 1000)) {
        if (k->probes < 2 && ready) { k->probes++; k->since = now; return DFUK_QUERY; }
        k->state = DFUK_BLOCKED;
      }
      break;
    case DFUK_REBOOTING:
      if (elapsed(now, k->since, 12000)) { k->state = DFUK_UNVERIFIED; break; }
      if (ready && elapsed(now, k->since, DFUK_REBOOT_DELAY_MS)) {
        k->state = DFUK_DFU_SENT; k->since = now; return DFUK_DFU;
      }
      break;
    case DFUK_DFU_SENT:
      if (elapsed(now, k->since, 1500)) k->state = DFUK_UNVERIFIED;
      break;
    default: break;
  }
  return DFUK_NONE;
}

void dfuk_reply(dfuk_t *k, uint32_t now, const uint32_t *w, size_t n, bool debug) {
  (void)now;
  if (!debug || !w || n < 1 || n > 7 || k->state == DFUK_FAULT) return;
  if (k->state == DFUK_PROBING && w[0] == DFUK_APPLE_QUERY_REPLY) {
    bool reboot = false, dfu = false;
    for (size_t i = 1; i < n; ++i) {
      // Apple packs 16-bit action IDs high-first, terminated by zero.
      uint16_t ids[2] = {(uint16_t)(w[i] >> 16), (uint16_t)w[i]};
      for (int j = 0; j < 2; ++j) {
        if (!ids[j]) { k->supported = reboot && dfu; return; }
        reboot |= ids[j] == 0x105; dfu |= ids[j] == 0x106;
      }
    }
    k->supported = reboot && dfu;
  }
  // An action ACK is only a controller acknowledgement, never proof of USB DFU.
  if (k->state == DFUK_DFU_SENT && w[0] == DFUK_APPLE_ACTION_REPLY) k->state = DFUK_ACKNOWLEDGED;
}

const char *dfuk_state_name(dfuk_state_t s) {
  static const char *names[] = {"waiting", "negotiating", "probing", "rebooting", "dfu_sent", "acknowledged", "unverified", "unsupported", "latched", "fault"};
  return (unsigned)s < sizeof(names)/sizeof(names[0]) ? names[s] : "unknown";
}
size_t dfuk_vdm_words(dfuk_action_t a, uint32_t out[3]) {
  if (a == DFUK_QUERY) { out[0] = DFUK_APPLE_QUERY; return 1; }
  if (a != DFUK_REBOOT && a != DFUK_DFU) return 0;
  out[0] = DFUK_APPLE_ACTION;
  out[1] = a == DFUK_DFU ? 0x106 : 0x105;
  out[2] = a == DFUK_DFU ? 0x80010000 : 0x80000000;
  return 3;
}
bool dfuk_valid_request(uint32_t r) {
  unsigned operating = (r >> 10) & 1023, maximum = r & 1023;
  return ((r >> 28) & 7) == 1 && !(r & (1u << 27)) && !(r & 0x80f00000u)
    && operating > 0 && operating <= 50 && maximum >= operating && maximum <= 50;
}
size_t dfuk_encode_packet(uint8_t out[40], uint16_t h, const uint32_t *w, size_t n, bool debug) {
  if (!out || n > 7 || (n && !w) || ((h >> 12) & 7) != n) return 0;
  size_t p = 0;
  out[p++] = 0x43; // FUSB302 FIFO register
  out[p++] = 0x12; // SYNC1
  out[p++] = debug ? 0x16 : 0x12; // RST2 / SYNC1
  out[p++] = debug ? 0x1b : 0x12; // SYNC3 / SYNC1
  out[p++] = 0x13; // SYNC2 => SOP'' Debug or SOP
  out[p++] = 0x80 | (2 + n * 4);
  out[p++] = h & 255; out[p++] = h >> 8;
  for (size_t i=0; i<n; ++i) for (unsigned j=0; j<4; ++j) out[p++] = w[i] >> (8*j);
  out[p++] = 0xff; out[p++] = 0x14; out[p++] = 0xfe; out[p++] = 0xa1;
  return p;
}
