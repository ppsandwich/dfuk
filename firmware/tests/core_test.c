#include "dfuk_core.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static void supported(dfuk_t *k) {
  uint32_t reply[]={DFUK_APPLE_QUERY_REPLY,0x46060606,0x02060301,0x03060106,0x01050303,0x08030809,0x01030000};
  dfuk_reply(k,5100,reply,7,true);
}
int main(void) {
  dfuk_t k; dfuk_init(&k,0,false,false);
  assert(dfuk_tick(&k,4999,true,true,true)==DFUK_NONE && k.state==DFUK_WAITING);
  dfuk_tick(&k,5000,true,true,true);
  assert(dfuk_tick(&k,5001,true,true,true)==DFUK_QUERY);
  supported(&k);
  assert(dfuk_tick(&k,5100,true,true,true)==DFUK_REBOOT && k.spent);
  assert(dfuk_tick(&k,7099,true,true,true)==DFUK_NONE);
  assert(dfuk_tick(&k,7100,true,true,true)==DFUK_DFU);
  for(unsigned t=7101;t<20000;t+=100) assert(dfuk_tick(&k,t,true,true,true)==DFUK_NONE);
  assert(k.state==DFUK_UNVERIFIED && k.spent);
  dfuk_tick(&k,20000,false,false,true);
  dfuk_tick(&k,34999,false,false,true); assert(k.spent);
  assert(dfuk_tick(&k,35000,false,false,true)==DFUK_CLEAR_LATCH && !k.spent);
  assert(dfuk_tick(&k,35001,false,false,true)==DFUK_NONE);

  dfuk_init(&k,0,true,false); dfuk_tick(&k,9000,true,true,true); assert(k.state==DFUK_LATCHED);
  dfuk_tick(&k,10000,false,false,true); dfuk_tick(&k,20000,true,true,true);
  assert(k.spent && k.state==DFUK_LATCHED); // transient CC loss does not clear persistent latch

  dfuk_init(&k,0,false,false); dfuk_tick(&k,5000,true,true,true); dfuk_tick(&k,5001,true,true,true);
  uint32_t wrong[]={DFUK_APPLE_QUERY_REPLY,0x01050000,0x01060000};
  dfuk_reply(&k,5010,wrong,3,true); assert(!k.supported); // ignore data after terminator
  uint32_t right[]={DFUK_APPLE_QUERY_REPLY,0x01060105,0};
  dfuk_reply(&k,5010,right,3,false); assert(!k.supported); // regular SOP is not a debug reply
  assert(dfuk_tick(&k,6001,true,true,true)==DFUK_QUERY);
  assert(dfuk_tick(&k,7001,true,true,true)==DFUK_NONE && k.state==DFUK_BLOCKED);
  assert(!k.spent);

  dfuk_init(&k,0,false,false); dfuk_tick(&k,5000,true,true,true); dfuk_tick(&k,5001,true,true,true); supported(&k);
  dfuk_tick(&k,5100,true,true,true);
  dfuk_tick(&k,5200,false,false,true); // reboot disconnect and reconnection still permit the DFU request
  assert(dfuk_tick(&k,7200,true,true,true)==DFUK_DFU);
  uint32_t ack[]={DFUK_APPLE_ACTION_REPLY}; dfuk_reply(&k,7300,ack,1,true); assert(k.state==DFUK_ACKNOWLEDGED);
  assert(dfuk_tick(&k,8000,true,true,false)==DFUK_NONE && k.state==DFUK_FAULT);
  assert(dfuk_tick(&k,50000,false,true,true)==DFUK_NONE && k.spent);

  dfuk_init(&k,0,false,true); assert(dfuk_tick(&k,50000,true,true,true)==DFUK_NONE && !k.spent);
  dfuk_init(&k,UINT32_MAX-1000,false,false); dfuk_tick(&k,4000,true,true,true);
  assert(k.state==DFUK_NEGOTIATING); // timer wrap

  assert(dfuk_valid_request(0x10000000 | (50<<10) | 50));
  assert(!dfuk_valid_request(0x20000000 | (50<<10) | 50));
  assert(!dfuk_valid_request(0x10000000 | (51<<10) | 51));
  assert(!dfuk_valid_request(0x18000000 | (10<<10) | 10));
  assert(!dfuk_valid_request(0x10000000));
  assert(!dfuk_valid_request(0x10000000 | (20<<10) | 10));

  uint32_t words[3]; assert(dfuk_vdm_words(DFUK_DFU,words)==3);
  assert(words[0]==0x05ac8012 && words[1]==0x106 && words[2]==0x80010000);
  uint8_t packet[40]; size_t n=dfuk_encode_packet(packet,0x314f,words,3,true);
  const uint8_t expected[]={0x43,0x12,0x16,0x1b,0x13,0x8e,0x4f,0x31,0x12,0x80,0xac,0x05,0x06,0x01,0,0,0,0,1,0x80,0xff,0x14,0xfe,0xa1};
  assert(n==sizeof(expected) && !memcmp(packet,expected,n));
  assert(dfuk_encode_packet(packet,0x714f,words,3,true)==0);
  assert(dfuk_encode_packet(packet,0,words,8,true)==0);
  puts("Firmware core: sequence, persistent latch, detach, unsupported replies, interlock, wrap and packet tests passed.");
}
