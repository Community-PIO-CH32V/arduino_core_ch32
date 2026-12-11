/*
  ArduinoBLE for the CH32V208: UUID parsing ("180F" or
  "19B10000-E8F2-537E-4F6C-D104768A1214") into the little-endian form used on air
*/

#ifndef _BLE_UUID_H_
#define _BLE_UUID_H_

#include <Arduino.h>

class BLEUuid {
public:
  BLEUuid(const char *str);

  const char *str() const { return _str; }
  const uint8_t *data() const { return _data; }
  uint8_t length() const { return _length; }  // 2 or 16, 0 if invalid

private:
  const char *_str;
  uint8_t _data[16];
  uint8_t _length;
};

#endif
