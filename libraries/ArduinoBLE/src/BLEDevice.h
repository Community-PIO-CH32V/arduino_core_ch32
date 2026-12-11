/*
  ArduinoBLE for the CH32V208: a remote device. In the peripheral role this is the
  connected central (BLE.central(), the argument of event handlers).
*/

#ifndef _BLE_DEVICE_H_
#define _BLE_DEVICE_H_

#include <Arduino.h>

enum BLEDeviceEvent {
  BLEConnected = 0,
  BLEDisconnected = 1,
  BLEDiscovered = 2,
  BLEConnectionParamsUpdated = 3,

  BLEDeviceLastEvent
};

class BLEDevice;

typedef void (*BLEDeviceEventHandler)(BLEDevice device);

class BLEDevice {
public:
  BLEDevice();
  BLEDevice(uint16_t connHandle, uint8_t addressType, const uint8_t address[6]);
  virtual ~BLEDevice() {}

  virtual void poll();
  virtual void poll(unsigned long timeout);

  virtual bool connected() const;
  virtual bool disconnect();

  virtual String address() const;
  virtual int rssi();

  // advertisement data of remote devices: only known in the central role
  virtual bool hasLocalName() const { return false; }
  virtual String localName() const { return String(""); }

  virtual operator bool() const;
  virtual bool operator==(const BLEDevice &rhs) const;
  virtual bool operator!=(const BLEDevice &rhs) const;

private:
  uint16_t _connHandle;
  uint8_t _addressType;
  uint8_t _address[6];
};

#endif
