/*
  ArduinoBLE for the CH32V208: a characteristic of a local service
*/

#ifndef _BLE_CHARACTERISTIC_H_
#define _BLE_CHARACTERISTIC_H_

#include <Arduino.h>

#include "BLEDescriptor.h"
#include "BLEDevice.h"
#include "BLEProperty.h"

enum BLECharacteristicEvent {
  BLESubscribed = 0,
  BLEUnsubscribed = 1,
  // BLERead = 2, from BLEProperty
  BLEWritten = 3,
  BLEUpdated = BLEWritten,  // alias

  BLECharacteristicEventLast
};

class BLECharacteristic;
class BLELocalCharacteristic;

typedef void (*BLECharacteristicEventHandler)(BLEDevice device, BLECharacteristic characteristic);

class BLECharacteristic {
public:
  BLECharacteristic();
  BLECharacteristic(const char *uuid, uint16_t properties, int valueSize, bool fixedLength = false);
  BLECharacteristic(const char *uuid, uint16_t properties, const char *value);
  BLECharacteristic(const BLECharacteristic &other);
  BLECharacteristic(BLELocalCharacteristic *local);
  virtual ~BLECharacteristic();

  BLECharacteristic &operator=(const BLECharacteristic &other);

  const char *uuid() const;

  uint8_t properties() const;

  int valueSize() const;
  const uint8_t *value() const;
  int valueLength() const;
  uint8_t operator[](int offset) const;

  int readValue(uint8_t value[], int length);
  int readValue(void *value, int length);
  int readValue(uint8_t &value);
  int readValue(int8_t &value);
  int readValue(uint16_t &value);
  int readValue(int16_t &value);
  int readValue(uint32_t &value);
  int readValue(int32_t &value);

  int writeValue(const uint8_t value[], int length, bool withResponse = true);
  int writeValue(const void *value, int length, bool withResponse = true);
  int writeValue(const char *value, bool withResponse = true);
  int writeValue(uint8_t value, bool withResponse = true);
  int writeValue(int8_t value, bool withResponse = true);
  int writeValue(uint16_t value, bool withResponse = true);
  int writeValue(int16_t value, bool withResponse = true);
  int writeValue(uint32_t value, bool withResponse = true);
  int writeValue(int32_t value, bool withResponse = true);

  // deprecated in ArduinoBLE, kept for older sketches
  int setValue(const uint8_t value[], int length) { return writeValue(value, length); }
  int setValue(const char *value) { return writeValue(value); }

  int broadcast();

  bool written();
  bool subscribed();
  // remote characteristics only (central role)
  bool valueUpdated() { return false; }

  void addDescriptor(BLEDescriptor &descriptor);

  operator bool() const;

  void setEventHandler(int event, BLECharacteristicEventHandler eventHandler);

  int descriptorCount() const;

protected:
  friend class BLEService;
  BLELocalCharacteristic *local() { return _local; }

private:
  BLELocalCharacteristic *_local;
};

#endif
