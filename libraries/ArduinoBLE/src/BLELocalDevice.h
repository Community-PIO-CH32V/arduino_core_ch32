/*
  ArduinoBLE for the CH32V208: the local device, available as the global "BLE"
*/

#ifndef _BLE_LOCAL_DEVICE_H_
#define _BLE_LOCAL_DEVICE_H_

#include "BLEAdvertisingData.h"
#include "BLEDevice.h"
#include "BLEService.h"

class BLELocalDevice {
public:
  BLELocalDevice();
  virtual ~BLELocalDevice() {}

  // starts the BLE stack; calling it again after end() just returns 1
  virtual int begin();
  // stops advertising and disconnects: WCH's stack can't be shut down
  virtual void end();

  // runs the BLE stack: events, GATT requests and the event handlers. Also runs
  // after every loop() and in BLEDevice::connected().
  virtual void poll();
  virtual void poll(unsigned long timeout);

  virtual bool connected() const;
  virtual bool disconnect();

  virtual String address() const;

  virtual int rssi();

  virtual bool setAdvertisedServiceUuid(const char *advertisedServiceUuid);
  virtual bool setAdvertisedService(const BLEService &service);
  virtual bool setAdvertisedServiceData(uint16_t uuid, const uint8_t data[], int length);
  virtual bool setManufacturerData(const uint8_t manufacturerData[], int manufacturerDataLength);
  virtual bool setManufacturerData(const uint16_t companyId, const uint8_t manufacturerData[], int manufacturerDataLength);
  virtual bool setLocalName(const char *localName);

  virtual void setAdvertisingData(BLEAdvertisingData &advertisingData);
  virtual void setScanResponseData(BLEAdvertisingData &scanResponseData);

  virtual void setDeviceName(const char *deviceName);
  virtual void setAppearance(uint16_t appearance);

  virtual void addService(BLEService &service);

  virtual int advertise();
  virtual void stopAdvertise();

  virtual BLEDevice central();

  // central role: scan for peripherals, then get them with available() or the
  // BLEDiscovered event. withDuplicates: report a device at every advertisement.
  virtual int scan(bool withDuplicates = false);
  virtual int scanForName(String name, bool withDuplicates = false);
  virtual int scanForUuid(String uuid, bool withDuplicates = false);
  virtual int scanForAddress(String address, bool withDuplicates = false);
  virtual void stopScan();
  virtual BLEDevice available();

  virtual void setEventHandler(BLEDeviceEvent event, BLEDeviceEventHandler eventHandler);

  // interval in units of 0.625 ms (default 160 = 100 ms)
  virtual void setAdvertisingInterval(uint16_t advertisingInterval);
  // preferred connection interval in units of 1.25 ms
  virtual void setConnectionInterval(uint16_t minimumConnectionInterval, uint16_t maximumConnectionInterval);
  virtual void setSupervisionTimeout(uint16_t supervisionTimeout);
  virtual void setConnectable(bool connectable);
  // how long connect() and the GATT procedures of the central role wait (default 5000 ms)
  virtual void setTimeout(unsigned long timeout);

  // CH32V208 specific: TX power in dBm (-18 to +7, rounded down to a supported step)
  virtual void setTxPower(int dBm);

private:
  BLEAdvertisingData _advertisingData;
  BLEAdvertisingData _scanResponseData;
};

extern BLELocalDevice &BLE;

#endif
