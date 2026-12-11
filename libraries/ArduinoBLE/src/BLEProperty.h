/*
  ArduinoBLE for the CH32V208: characteristic properties (same values as ArduinoBLE
  and the Bluetooth Core Specification, Vol 3, Part G, 3.3.1.1)
*/

#ifndef _BLE_PROPERTY_H_
#define _BLE_PROPERTY_H_

enum BLEProperty {
  BLEBroadcast            = 0x01,
  BLERead                 = 0x02,
  BLEWriteWithoutResponse = 0x04,
  BLEWrite                = 0x08,
  BLENotify               = 0x10,
  BLEIndicate             = 0x20,
  BLEAuthSignedWrite      = 1 << 6,
  BLEExtProp              = 1 << 7,
};

#endif
