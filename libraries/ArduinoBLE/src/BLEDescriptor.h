/*
  ArduinoBLE for the CH32V208: a descriptor of a local characteristic (read-only)
*/

#ifndef _BLE_DESCRIPTOR_H_
#define _BLE_DESCRIPTOR_H_

#include <Arduino.h>

class BLELocalDescriptor;

class BLEDescriptor {
public:
  BLEDescriptor();
  BLEDescriptor(const char *uuid, const uint8_t value[], int valueSize);
  BLEDescriptor(const char *uuid, const char *value);
  BLEDescriptor(const BLEDescriptor &other);
  virtual ~BLEDescriptor();

  BLEDescriptor &operator=(const BLEDescriptor &other);

  const char *uuid() const;

  int valueSize() const;
  const uint8_t *value() const;
  int valueLength() const;
  uint8_t operator[](int offset) const;

  int readValue(uint8_t value[], int length);
  int readValue(void *value, int length);

  operator bool() const;

protected:
  friend class BLECharacteristic;
  BLELocalDescriptor *local() { return _local; }

private:
  BLELocalDescriptor *_local;
};

#endif
