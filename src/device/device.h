#ifndef DEVICE_H
#define DEVICE_H

#include <Arduino.h>

#include "../libs/UnixTime.h"
#include "./gpio/gpio.h"

extern Device device;

void setupDevice();
void setupFirstDevice();
void loopDevice(uint32_t now);
void onWsEventDevice(void* arg, uint8_t* data, size_t len, uint32_t clientId, uint8_t task);
void onSendDevice();

#endif
