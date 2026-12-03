#ifndef DEVICE_H
#define DEVICE_H

#include <Arduino.h>

#include "../libs/UnixTime.h"
#include "./gpio/gpio.h"

// KC868-A2 V2.3
#define GPIO_RELAY1 2
#define GPIO_RELAY2 15
#define GPIO_INPUT1 36
#define GPIO_INPUT2 39

#define DEVICE_INPUT_COUNT 2
#define DEVICE_OUTPUT_COUNT 2

extern Device device;

void setupDevice();
void setupFirstDevice();
void deviceGPIO(Port* port, uint8_t type);
void loopDevice(uint32_t now);
void onWsEventDevice(void* arg, uint8_t* data, size_t len, uint32_t clientId, uint8_t task);
void onSendDevice();
void setOutput();
void getInput();

#endif
