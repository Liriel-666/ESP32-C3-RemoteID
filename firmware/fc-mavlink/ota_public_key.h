#pragma once
#include <Arduino.h>

// Placeholder only. Generate the real per-variant key pair with
// tools/remoteid_update_tool.py. The private key must never be committed.
#ifndef REMOTEID_OTA_PUBLIC_KEY_READY
#define REMOTEID_OTA_PUBLIC_KEY_READY 0
#endif
static const uint8_t OTA_PUBLIC_KEY[] PROGMEM = { 0x00 };
static const size_t OTA_PUBLIC_KEY_LEN = sizeof(OTA_PUBLIC_KEY);
