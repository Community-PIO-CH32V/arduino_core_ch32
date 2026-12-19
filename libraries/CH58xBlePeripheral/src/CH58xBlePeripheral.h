#ifndef CH58XBLEPERIPHERAL_H
#define CH58XBLEPERIPHERAL_H

#include <Arduino.h>
#include "CH58xBLE_LIB.h"

// #include "BLEBondStore.h"
#include "BLECentral.h"
// #include "BLEConstantCharacteristic.h"
#include "BLEDescriptor.h"
#include "BLEDevice.h"
// #include "BLEFixedLengthCharacteristic.h"
#include "BLELocalAttribute.h"
// #include "BLEProgmemConstantCharacteristic.h"
// #include "BLERemoteAttribute.h"
// #include "BLERemoteCharacteristic.h"
// #include "BLERemoteService.h"
#include "BLEService.h"
#include "BLETypedCharacteristics.h"

#include "CH58xBleTmos.h"

enum BLEPeripheralEvent {
  BLEConnected = 0,
  BLEDisconnected = 1,
  BLEBonded = 2,
  BLERemoteServicesDiscovered = 3
};

typedef void (*BLEPeripheralEventHandler)(BLECentral& central);

class CH58xBlePeripheral : public BLEDeviceEventListener, public BLECharacteristicValueChangeListener, public BLERemoteCharacteristicValueChangeListener
{
  public:
    CH58xBlePeripheral();


    void begin();
    void poll();
    // void end();

    void setLocalName(const char *_localName);
    void setAdvertisedServiceUuid(const char* _advertisedServiceUuid);

    void addAttribute(BLELocalAttribute& _attribute);
    void addLocalAttribute(BLELocalAttribute& _localAttribute);
    void addRemoteAttribute(BLERemoteAttribute& _remoteAttribute);

    void disconnect();

    void startBle(int _loopIntervalMs = 20);

    BLECentral central();
    bool connected();

    void setEventHandler(BLEPeripheralEvent event, BLEPeripheralEventHandler eventHandler);
  
  private:
    void initLocalAttributes();

  protected:
    bool characteristicValueChanged(BLECharacteristic& characteristic);
    virtual void BLEDeviceConnected(BLEDevice& device, const unsigned char* address);
    virtual void BLEDeviceDisconnected(BLEDevice& device);

    virtual void BLEDeviceCharacteristicValueChanged(BLEDevice& device, BLECharacteristic& characteristic, const unsigned char* value, unsigned char valueLength);

  public:

    BLEDevice*                     device;
    CH58xBleTmos                   ch58xBleTmos;

    const char*                    localName;
    const char*                    advertisedServiceUuid;

    BLELocalAttribute**            localAttributes;
    unsigned char                  numLocalAttributes;
    BLERemoteAttribute**           remoteAttributes;
    unsigned char                  numRemoteAttributes;

    // seems not needed for TMOS
    // BLEService                     genericAccessService;
    // BLECharacteristic              deviceNameCharacteristic;
    // BLECharacteristic              appearanceCharacteristic;
    // BLEService                     genericAttributeService;
    // BLECharacteristic              servicesChangedCharacteristic;

    BLERemoteService               remoteGenericAttributeService;
    BLERemoteCharacteristic        remoteServicesChangedCharacteristic;

    BLECentral                     _central;
    BLEPeripheralEventHandler      _eventHandlers[4];


};




#endif // CH58XBLEPERIPHERAL_H

