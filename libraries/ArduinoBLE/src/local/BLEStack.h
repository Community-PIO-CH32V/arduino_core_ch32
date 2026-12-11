/*
  ArduinoBLE for the CH32V208: the interface between the attribute objects and the
  WCH stack glue in BLELocalDevice.cpp
*/

#ifndef _BLE_STACK_H_
#define _BLE_STACK_H_

#include "BLEDevice.h"

class BLELocalCharacteristic;

// sends the current value as notification/indication if the central subscribed
void bleStackSendValue(BLELocalCharacteristic *characteristic);
// the connected central (an empty BLEDevice without connection)
BLEDevice bleStackCentral();

#endif
