/*
  ArduinoBLE for the CH32V208: a local service
*/

#ifndef _BLE_SERVICE_H_
#define _BLE_SERVICE_H_

#include "BLECharacteristic.h"

class BLELocalService;

class BLEService {
public:
  BLEService();
  BLEService(const char *uuid);
  BLEService(const BLEService &other);
  BLEService(BLELocalService *local);
  virtual ~BLEService();

  BLEService &operator=(const BLEService &other);

  const char *uuid() const;

  void addCharacteristic(BLECharacteristic &characteristic);

  operator bool() const;

  int characteristicCount() const;
  bool hasCharacteristic(const char *uuid) const;
  BLECharacteristic characteristic(int index) const;
  BLECharacteristic characteristic(const char *uuid) const;

protected:
  friend class BLELocalDevice;
  BLELocalService *local() { return _local; }

private:
  BLELocalService *_local;
};

#endif
