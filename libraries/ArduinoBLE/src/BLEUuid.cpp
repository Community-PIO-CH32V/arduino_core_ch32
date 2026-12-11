/*
  ArduinoBLE for the CH32V208: UUID parsing
*/

#include "BLEUuid.h"

#include <string.h>

// Bluetooth Base UUID 00000000-0000-1000-8000-00805F9B34FB, little-endian
static const uint8_t BASE_UUID[16] = {
  0xFB, 0x34, 0x9B, 0x5F, 0x80, 0x00, 0x00, 0x80, 0x00, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

static int hexValue(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

BLEUuid::BLEUuid(const char *str) : _str(str), _length(0) {
  memset(_data, 0, sizeof(_data));
  if (str == NULL) {
    return;
  }

  // collect the hex digits (big-endian as written), skipping dashes
  uint8_t be[16];
  int nibbles = 0;
  for (const char *p = str; *p != '\0'; p++) {
    if (*p == '-') {
      continue;
    }
    int v = hexValue(*p);
    if (v < 0 || nibbles >= 32) {
      return;  // invalid character or too long
    }
    if ((nibbles & 1) == 0) {
      be[nibbles / 2] = v << 4;
    } else {
      be[nibbles / 2] |= v;
    }
    nibbles++;
  }

  int bytes = nibbles / 2;
  if (nibbles & 1) {
    return;
  }
  if (bytes == 2 || bytes == 16) {
    for (int i = 0; i < bytes; i++) {
      _data[i] = be[bytes - 1 - i];
    }
    _length = bytes;
  } else if (bytes == 4) {
    // 32-bit UUIDs don't exist in ATT: expand them with the Base UUID
    memcpy(_data, BASE_UUID, 16);
    for (int i = 0; i < 4; i++) {
      _data[12 + i] = be[3 - i];
    }
    _length = 16;
  }
}
