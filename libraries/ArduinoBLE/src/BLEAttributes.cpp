/*
  ArduinoBLE for the CH32V208: BLEService, BLECharacteristic and BLEDescriptor, the
  handles to the attribute objects in local/
*/

#include "BLEService.h"
#include "local/BLELocalAttribute.h"

// helpers for the handle classes: retain the new object, release the old one
template <typename T> static T *bleRetain(T *local) {
  if (local != NULL) {
    local->retain();
  }
  return local;
}

template <typename T> static void bleRelease(T *local) {
  if (local != NULL && local->release() == 0) {
    delete local;
  }
}

/* BLEDescriptor */

BLEDescriptor::BLEDescriptor() : _local(NULL) {}

BLEDescriptor::BLEDescriptor(const char *uuid, const uint8_t value[], int valueSize)
  : _local(bleRetain(new BLELocalDescriptor(uuid, value, valueSize))) {}

BLEDescriptor::BLEDescriptor(const char *uuid, const char *value)
  : _local(bleRetain(new BLELocalDescriptor(uuid, (const uint8_t *)value, strlen(value)))) {}

BLEDescriptor::BLEDescriptor(const BLEDescriptor &other) : _local(bleRetain(other._local)) {}

BLEDescriptor::~BLEDescriptor() {
  bleRelease(_local);
}

BLEDescriptor &BLEDescriptor::operator=(const BLEDescriptor &other) {
  if (this != &other) {
    BLELocalDescriptor *old = _local;
    _local = bleRetain(other._local);
    bleRelease(old);
  }
  return *this;
}

const char *BLEDescriptor::uuid() const {
  return _local ? _local->uuid() : "";
}

int BLEDescriptor::valueSize() const {
  return _local ? _local->valueSize() : 0;
}

const uint8_t *BLEDescriptor::value() const {
  return _local ? _local->value() : NULL;
}

int BLEDescriptor::valueLength() const {
  return valueSize();
}

uint8_t BLEDescriptor::operator[](int offset) const {
  return (_local && offset >= 0 && offset < _local->valueSize()) ? _local->value()[offset] : 0;
}

int BLEDescriptor::readValue(uint8_t value[], int length) {
  int n = valueLength();
  if (n > length) {
    n = length;
  }
  if (n > 0) {
    memcpy(value, this->value(), n);
  }
  return n;
}

int BLEDescriptor::readValue(void *value, int length) {
  return readValue((uint8_t *)value, length);
}

BLEDescriptor::operator bool() const {
  return _local != NULL;
}

/* BLECharacteristic */

BLECharacteristic::BLECharacteristic() : _local(NULL) {}

BLECharacteristic::BLECharacteristic(const char *uuid, uint16_t properties, int valueSize, bool fixedLength)
  : _local(bleRetain(new BLELocalCharacteristic(uuid, properties, valueSize, fixedLength))) {}

BLECharacteristic::BLECharacteristic(const char *uuid, uint16_t properties, const char *value)
  : _local(bleRetain(new BLELocalCharacteristic(uuid, properties, value))) {}

BLECharacteristic::BLECharacteristic(const BLECharacteristic &other) : _local(bleRetain(other._local)) {}

BLECharacteristic::BLECharacteristic(BLELocalCharacteristic *local) : _local(bleRetain(local)) {}

BLECharacteristic::~BLECharacteristic() {
  bleRelease(_local);
}

BLECharacteristic &BLECharacteristic::operator=(const BLECharacteristic &other) {
  if (this != &other) {
    BLELocalCharacteristic *old = _local;
    _local = bleRetain(other._local);
    bleRelease(old);
  }
  return *this;
}

const char *BLECharacteristic::uuid() const {
  return _local ? _local->uuid() : "";
}

uint8_t BLECharacteristic::properties() const {
  return _local ? _local->properties() : 0;
}

int BLECharacteristic::valueSize() const {
  return _local ? _local->valueSize() : 0;
}

const uint8_t *BLECharacteristic::value() const {
  return _local ? _local->value() : NULL;
}

int BLECharacteristic::valueLength() const {
  return _local ? _local->valueLength() : 0;
}

uint8_t BLECharacteristic::operator[](int offset) const {
  return (_local && offset >= 0 && offset < _local->valueLength()) ? _local->value()[offset] : 0;
}

int BLECharacteristic::readValue(uint8_t value[], int length) {
  int n = valueLength();
  if (n > length) {
    n = length;
  }
  if (n > 0) {
    memcpy(value, this->value(), n);
  }
  return n;
}

int BLECharacteristic::readValue(void *value, int length) {
  return readValue((uint8_t *)value, length);
}

int BLECharacteristic::readValue(uint8_t &value) {
  value = 0;
  return readValue((uint8_t *)&value, sizeof(value));
}

int BLECharacteristic::readValue(int8_t &value) {
  value = 0;
  return readValue((uint8_t *)&value, sizeof(value));
}

int BLECharacteristic::readValue(uint16_t &value) {
  value = 0;
  return readValue((uint8_t *)&value, sizeof(value));
}

int BLECharacteristic::readValue(int16_t &value) {
  value = 0;
  return readValue((uint8_t *)&value, sizeof(value));
}

int BLECharacteristic::readValue(uint32_t &value) {
  value = 0;
  return readValue((uint8_t *)&value, sizeof(value));
}

int BLECharacteristic::readValue(int32_t &value) {
  value = 0;
  return readValue((uint8_t *)&value, sizeof(value));
}

int BLECharacteristic::writeValue(const uint8_t value[], int length, bool withResponse) {
  (void)withResponse;  // only for remote characteristics
  return _local ? _local->writeValue(value, length) : 0;
}

int BLECharacteristic::writeValue(const void *value, int length, bool withResponse) {
  return writeValue((const uint8_t *)value, length, withResponse);
}

int BLECharacteristic::writeValue(const char *value, bool withResponse) {
  return writeValue((const uint8_t *)value, strlen(value), withResponse);
}

int BLECharacteristic::writeValue(uint8_t value, bool withResponse) {
  return writeValue((const uint8_t *)&value, sizeof(value), withResponse);
}

int BLECharacteristic::writeValue(int8_t value, bool withResponse) {
  return writeValue((const uint8_t *)&value, sizeof(value), withResponse);
}

int BLECharacteristic::writeValue(uint16_t value, bool withResponse) {
  return writeValue((const uint8_t *)&value, sizeof(value), withResponse);
}

int BLECharacteristic::writeValue(int16_t value, bool withResponse) {
  return writeValue((const uint8_t *)&value, sizeof(value), withResponse);
}

int BLECharacteristic::writeValue(uint32_t value, bool withResponse) {
  return writeValue((const uint8_t *)&value, sizeof(value), withResponse);
}

int BLECharacteristic::writeValue(int32_t value, bool withResponse) {
  return writeValue((const uint8_t *)&value, sizeof(value), withResponse);
}

int BLECharacteristic::broadcast() {
  return 0;  // not supported by the peripheral role
}

bool BLECharacteristic::written() {
  return _local ? _local->written() : false;
}

bool BLECharacteristic::subscribed() {
  return _local ? _local->subscribed() : false;
}

void BLECharacteristic::addDescriptor(BLEDescriptor &descriptor) {
  if (_local && descriptor.local()) {
    _local->addDescriptor(descriptor.local());
  }
}

BLECharacteristic::operator bool() const {
  return _local != NULL;
}

void BLECharacteristic::setEventHandler(int event, BLECharacteristicEventHandler eventHandler) {
  if (_local) {
    _local->setEventHandler(event, eventHandler);
  }
}

int BLECharacteristic::descriptorCount() const {
  return _local ? _local->descriptorCount() : 0;
}

/* BLEService */

BLEService::BLEService() : _local(NULL) {}

BLEService::BLEService(const char *uuid) : _local(bleRetain(new BLELocalService(uuid))) {}

BLEService::BLEService(const BLEService &other) : _local(bleRetain(other._local)) {}

BLEService::BLEService(BLELocalService *local) : _local(bleRetain(local)) {}

BLEService::~BLEService() {
  bleRelease(_local);
}

BLEService &BLEService::operator=(const BLEService &other) {
  if (this != &other) {
    BLELocalService *old = _local;
    _local = bleRetain(other._local);
    bleRelease(old);
  }
  return *this;
}

const char *BLEService::uuid() const {
  return _local ? _local->uuid() : "";
}

void BLEService::addCharacteristic(BLECharacteristic &characteristic) {
  if (_local && characteristic.local()) {
    _local->addCharacteristic(characteristic.local());
  }
}

BLEService::operator bool() const {
  return _local != NULL;
}

int BLEService::characteristicCount() const {
  return _local ? _local->characteristicCount() : 0;
}

bool BLEService::hasCharacteristic(const char *uuid) const {
  return (bool)characteristic(uuid);
}

BLECharacteristic BLEService::characteristic(int index) const {
  if (_local == NULL || index < 0) {
    return BLECharacteristic();
  }
  BLELocalCharacteristic *c = _local->characteristic(index);
  return c ? BLECharacteristic(c) : BLECharacteristic();
}

BLECharacteristic BLEService::characteristic(const char *uuid) const {
  if (_local == NULL) {
    return BLECharacteristic();
  }
  BLEUuid wanted(uuid);
  for (unsigned int i = 0; i < _local->characteristicCount(); i++) {
    BLELocalCharacteristic *c = _local->characteristic(i);
    const BLEUuid &have = c->uuidData();
    if (have.length() == wanted.length() && memcmp(have.data(), wanted.data(), have.length()) == 0) {
      return BLECharacteristic(c);
    }
  }
  return BLECharacteristic();
}
