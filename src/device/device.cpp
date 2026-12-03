#include "./device.h"

#include "../config/ConfigStore.h"
#include "../const/features.h"
#if VUESP_SCRIPT
#include "../data/DataSchema.h"
#include "../diag/diag.h"
#include "../files/files.h"
#include "../init/init.h"
#include "../runner/bytecode/BytecodeService.h"
#endif

#define DEVICE_EVENT_INTERVAL_MS 50
#define DEVICE_INPUT_POLL_MS 50

Buffer myBuffer = {KEY_BUFFER};

// input/output are raw masks: input bit 1 means the opto input is inactive
// (active low), output bit 1 means the relay is on (active high).
Device device = {KEY_DEVICE, 0, 0, 0, 0, 0, 0, "text"};
uint32_t lastTimeDevice = 0;
uint32_t lastTimeInfo = 0;
static uint32_t lastEventPoll = 0;
static uint32_t lastInputRead = 0;

struct InputState {
  uint8_t value;
  uint8_t valueOld;
  uint8_t count;
  uint8_t isPressed;
  uint32_t pressStart;
};

static InputState inputStates[DEVICE_INPUT_COUNT];

// Function ids come from vuesp.config.yaml (script.functions).
static constexpr uint8_t kFunctionInput = 6;
static constexpr uint8_t kFunctionOutput = 7;

void onWsEventDevice(void* arg, uint8_t* data, size_t len, uint32_t clientId, uint8_t task) {
  (void)clientId;
  AwsFrameInfo* info = (AwsFrameInfo*)arg;
  if (task == KEY_DEVICE && info->len == sizeof(device) && len >= sizeof(device)) {
    memcpy(&device, data, sizeof(device));
  }
}

void onSendDevice() {
  wsSendAll((uint8_t*)&device, sizeof(device));
}

void getInput() {
  uint16_t value = 0;
  if (digitalRead(GPIO_INPUT1) == HIGH) value |= 1u << 0;
  if (digitalRead(GPIO_INPUT2) == HIGH) value |= 1u << 1;
  device.input = value;
}

void getOutput() {
  uint16_t value = 0;
  if (digitalRead(GPIO_RELAY1) == HIGH) value |= 1u << 0;
  if (digitalRead(GPIO_RELAY2) == HIGH) value |= 1u << 1;
  device.output = value;
}

void setOutput() {
  digitalWrite(GPIO_RELAY1, (device.output & (1u << 0)) ? HIGH : LOW);
  digitalWrite(GPIO_RELAY2, (device.output & (1u << 1)) ? HIGH : LOW);
}

static void inputEvent(uint8_t index, uint8_t type, uint8_t value, uint8_t count) {
#if VUESP_SCRIPT
  switch (type) {
    case EVENT_CLICK:
      bytecodeService.vm().emitEvent("port_c", 3, (int32_t)index, (int32_t)value, (int32_t)count);
      break;
    case EVENT_LONG_PRESS:
      bytecodeService.vm().emitEvent("port_l", 2, (int32_t)index, (int32_t)value);
      break;
    case EVENT_REPEAT:
      bytecodeService.vm().emitEvent("port_r", 2, (int32_t)index, (int32_t)value);
      break;
    default:
      break;
  }
#else
  (void)index;
  (void)type;
  (void)value;
  (void)count;
#endif
}

static bool readInputs(uint32_t now) {
  const uint16_t previous = device.input;
  getInput();
  const uint16_t changed = (uint16_t)(previous ^ device.input);
  if (!changed) return false;

  for (uint8_t i = 0; i < DEVICE_INPUT_COUNT; i++) {
    if ((changed & (1u << i)) == 0) continue;
    InputState& state = inputStates[i];
    const uint8_t value = (uint8_t)((device.input >> i) & 1);
    // Opto input is active low: 0 means pressed.
    state.isPressed = !value;
    if (state.isPressed) {
      state.count++;
      state.pressStart = now;
    }
    state.valueOld = state.value;
    state.value = value;
  }
  return true;
}

static void processInputEvents(uint32_t now) {
  for (uint8_t i = 0; i < DEVICE_INPUT_COUNT; i++) {
    InputState& state = inputStates[i];
    const uint32_t elapsed = now - state.pressStart;

    if (elapsed > REPEAT_START_TIME) {
      if (state.isPressed && state.count == 1) inputEvent(i, EVENT_REPEAT, state.value, state.count);
      else if (!state.isPressed) state.count = 0;
    } else if (elapsed > LONG_PRESS_TIME) {
      if (!state.isPressed && state.count == 1) {
        inputEvent(i, EVENT_LONG_PRESS, state.value, state.count);
        state.count = 0;
      }
    } else if (elapsed > CLICK_WINDOW) {
      if (!state.isPressed && state.count) {
        inputEvent(i, EVENT_CLICK, state.value, state.count);
        state.count = 0;
      }
    }
  }
}

void deviceGPIO(Port* port, uint8_t type) {
  (void)port;
  (void)type;
}

#if VUESP_SCRIPT
// input(n) — n: 1..2. Returns the raw opto level: 0 means active.
bool inputHandler(uint8_t paramCount, const Value* params, Value& result, void* userData) {
  (void)userData;
  if (paramCount != 1) return false;
  const uint32_t pin = params[0].uintVal;
  if (pin < 1 || pin > DEVICE_INPUT_COUNT) return false;
  result.type = VAL_UINT;
  result.uintVal = (device.input >> (pin - 1)) & 1;
  return true;
}

// output(n[, state]) — n: 1..2. 1 turns the relay on (active high).
bool outputHandler(uint8_t paramCount, const Value* params, Value& result, void* userData) {
  (void)userData;
  if (paramCount < 1) return false;
  const uint32_t pin = params[0].uintVal;
  if (pin < 1 || pin > DEVICE_OUTPUT_COUNT) return false;

  if (paramCount >= 2) {
    if (params[1].uintVal) bitSet(device.output, (uint8_t)(pin - 1));
    else bitClear(device.output, (uint8_t)(pin - 1));
    setOutput();
    onSendDevice();
  }

  result.type = VAL_UINT;
  result.uintVal = (device.output >> (pin - 1)) & 1;
  return true;
}
#endif

void setupDevice() {
#if VUESP_SCRIPT
  bytecodeService.addData("device", &device, kDeviceFields, kDeviceFieldCount);
  bytecodeService.addData("info", &infoFS, kInfoFields, kInfoFieldCount);
  bytecodeService.vm().registerFunction(kFunctionInput, inputHandler);
  bytecodeService.vm().registerFunction(kFunctionOutput, outputHandler);
#endif

  pinMode(GPIO_RELAY1, OUTPUT);
  pinMode(GPIO_RELAY2, OUTPUT);
  pinMode(GPIO_INPUT1, INPUT);
  pinMode(GPIO_INPUT2, INPUT);

  device.output = 0;
  setOutput();
  getOutput();
  getInput();

  for (uint8_t i = 0; i < DEVICE_INPUT_COUNT; i++) {
    const uint8_t value = (uint8_t)((device.input >> i) & 1);
    inputStates[i] = {value, value, 0, 0, 0};
  }
}

void setupFirstDevice() {
  const TConfigStatus status =
      configStore.read("device", &device, sizeof(device), CONFIG_DEVICE_VERSION);
  if (status == TConfigStatus::Ok) {
    device.command = 0;
  }
#if VUESP_LOG_LEVEL >= 1
  else if (status != TConfigStatus::NotFound) {
    Serial.printf("[config] device read: %d\n", (int)status);
  }
#endif
}

void loopDevice(uint32_t now) {
  if (now - lastEventPoll >= DEVICE_EVENT_INTERVAL_MS) {
    lastEventPoll = now;
    processInputEvents(now);
  }

  if (now - lastInputRead >= DEVICE_INPUT_POLL_MS) {
    lastInputRead = now;
    if (readInputs(now)) onSendDevice();
  }

  if (now - lastTimeDevice > 10000) {
    lastTimeDevice = now;
    getOutput();
    onSendDevice();
  }

#if VUESP_SCRIPT
  // Scripts read info directly from RAM, so refresh it even without a UI.
  if (now - lastTimeInfo > 5000) {
    lastTimeInfo = now;
    getInfo(&infoFS);
    diagFillInfo(infoFS);
  }
#endif

  if (tasks[KEY_BUFFER]) {
    wsSendAll((uint8_t*)&myBuffer, sizeof(myBuffer));
    tasks[KEY_BUFFER] = 0;
  }

  if (tasks[KEY_DEVICE]) {
    if (device.command == CMD_SET) {
      setOutput();
    } else if (device.command == CMD_SAVE) {
      const TConfigStatus status =
          configStore.write("device", &device, sizeof(device), CONFIG_DEVICE_VERSION);
#if VUESP_LOG_LEVEL >= 1
      if (status != TConfigStatus::Ok) {
        Serial.printf("[device] write: %d\n", (int)status);
      }
#endif
    } else {
      getInput();
      getOutput();
    }

    device.command = 0;
    tasks[KEY_DEVICE] = 0;
    onSendDevice();
  }
}
