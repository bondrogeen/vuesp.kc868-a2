// Demo sequence: blink relay 1 three times, then leave it off.
// A2 relays are active high: $p2 = 1 = on, $p2 = 0 = off.

$u0 = 0;
while ($u0 < 3) {
  $p2 = 1;
  wait(300ms);
  $p2 = 0;
  wait(300ms);
  $u0 = $u0 + 1;
}

$p15 = 1;
wait(500ms);
$p15 = 0;
log('gpio_demo done');
