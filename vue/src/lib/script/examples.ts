export interface BytecodeExample {
  readonly name: string;
  readonly source: string;
}

// Ready-to-compile sources for the bytecode studio. Names use the same
// lowercase format as the device script pack.
export const BYTECODE_EXAMPLES: readonly BytecodeExample[] = [
  {
    name: 'boot',
    source: `log('boot', $info.firmware);
$p2 = 1;
wait(500ms);
$p2 = 0;
log('boot done');
`,
  },
  {
    name: 'blink',
    source: `// Relay 1.
$u0 = 0;
while ($u0 < 5) {
  $p2 = 1;
  wait(500ms);
  $p2 = 0;
  wait(500ms);
  $u0 = $u0 + 1;
}
`,
  },
  {
    name: 'button',
    source: `// A2: GPIO inputs 36/39, raw 0 = active.
// Button gestures require "Button" mode in GPIO.
on('btn', (gpio, value) => {
  log('switch', gpio, value);
});
on('btn_c', (gpio, value, count) => {
  log('button', gpio, value, count);
});
`,
  },
  {
    name: 'time',
    source: `on('time', (hours, minutes) => {
  log('time', hours, minutes);
});
`,
  },
  {
    name: 'counter',
    source: `$u0 = 1;
while ($u0 <= 5) {
  log('counter', $u0);
  $u0 = $u0 + 1;
  wait(1s);
}
log('done');
`,
  },
  {
    name: 'expressions',
    source: `$u0 = 7;
$u1 = 3;
log('sum', $u0 + $u1, 'mul', $u0 * $u1, 'mod', $u0 % $u1);
$s0 = 'Vuesp';
log('text', $s0, 'len', len($s0));
`,
  },
  {
    name: 'array',
    source: `$a0 = [1, 2, 3];
log('len', len($a0), 'first', get($a0, 0));
set($a0, 0, 10);
log('new', get($a0, 0));
`,
  },
  {
    name: 'info',
    source: `log('info', $info.firmware, $info.date);
$info.date = 1700000000;
log('date', $info.date);
`,
  },
  {
    name: 'chain',
    source: `call('info');
call('blink');
`,
  },
  {
    name: 'button_toggle',
    source: `// Input GPIO36 toggles relay 1.
on('btn_c', (gpio) => {
  if (gpio == 36) {
    $p2 = $p2 ? 0 : 1;
    log('relay', gpio, $p2);
  }
});
`,
  },
  {
    name: 'button_long',
    source: `// Click toggles relay 1; long press turns both relays off.
$u0 = 0;

on('btn_c', (gpio, value, count) => {
  $u0 = $u0 + 1;
  if (gpio == 36) {
    $p2 = $p2 ? 0 : 1;
  }
  log('click', gpio, count, $u0);
});

on('btn_l', (gpio, value) => {
  $p2 = 0;
  $p15 = 0;
  log('long', gpio, value);
});
`,
  },
  {
    name: 'heartbeat',
    source: `// Relay 1: pulse once per second.
$u0 = 0;

while (1) {
  $u0 = $u0 + 1;
  $p2 = $p2 ? 0 : 1;
  log('beat', $u0);
  wait(1s);
}
`,
  },
];
