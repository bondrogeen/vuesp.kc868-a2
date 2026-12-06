// A2 has no I2C port expander: IN1/IN2 are regular GPIO inputs (36/39).
// Raw GPIO: 0 = active. Button gestures require "Button" mode in GPIO.

on('btn', (gpio, value) => {
  log('state', gpio, value);
});

on('btn_c', (gpio) => {
  if (gpio == 36) {
    $p2 = $p2 ? 0 : 1;
    log('relay 1', gpio, $p2);
  } else if (gpio == 39) {
    $p15 = $p15 ? 0 : 1;
    log('relay 2', gpio, $p15);
  }
});

on('btn_l', () => {
  if ($p2 && $p15) {
    $p2 = 0;
    $p15 = 0;
  } else {
    $p2 = 1;
    $p15 = 1;
  }
  log('long', $p2, $p15);
});

on('btn_r', (gpio) => {
  log('repeat', gpio);
});
