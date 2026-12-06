#include "../const/features.h"

#if VUESP_MODBUS

#include <Arduino.h>

#include "../modbus/board.h"
#include "../gpio/gpio.h"
#include "./device.h"

// KC868-A2 V2.3: relays on GPIO2/15 are active high, opto inputs on
// GPIO36/39 are active low. The Modbus map sets invert: true for discretes and
// invert: false for coils, so these hooks expose the raw device masks.
static Port* findBoardPort(uint8_t gpio) {
  for (int i = 0; i < ports_len; i++) {
    if (ports[i].gpio == gpio) return &ports[i];
  }
  return nullptr;
}

bool modbusBoardReadInput(uint16_t index) {
  Port* port = findBoardPort(index == 0 ? 36 : 39);
  return port ? !port->value : false;
}

bool modbusBoardReadOutput(uint16_t index) {
  Port* port = findBoardPort(index == 0 ? 2 : 15);
  return port ? port->value != 0 : false;
}

bool modbusBoardWriteOutput(uint16_t index, bool on) {
  if (index >= 2) return false;
  const uint8_t gpio = index == 0 ? 2 : 15;
  Port* port = findBoardPort(gpio);
  if (!port) return false;
  port->value = on ? 1 : 0;
  setValue(gpio, port->value);
  updatePort(gpio, port->value);
  return true;
}

bool modbusBoardReadInputRaw(uint16_t index) {
  Port* port = findBoardPort(index == 0 ? 36 : 39);
  return port ? port->value != 0 : false;
}

bool modbusBoardReadOutputRaw(uint16_t index) {
  Port* port = findBoardPort(index == 0 ? 2 : 15);
  return port ? port->value != 0 : false;
}
bool modbusBoardWriteAnalog(uint8_t gpio, uint16_t value) {
  (void)gpio;
  (void)value;
  return false;
}

#endif
