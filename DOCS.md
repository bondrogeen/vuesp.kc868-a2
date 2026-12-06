# KC868-A2 — 2 реле, 2 входа, Ethernet и Modbus

**Коротко:** `vuesp.kc868-a2` — прошивка Vuesp **6.8.0** для платы **KinCony KC868-A2 V2.3** на ESP32-WROOM-32E. Два реле, два оптоизолированных входа, два терминала 1-Wire, Ethernet LAN8720A, RS485 Modbus RTU slave/master и локальный веб-интерфейс.

## Что это за устройство

KC868-A2 — компактный контроллер автоматизации на ESP32:

- 2 реле 10 A 250 V с клеммами NO/COM/NC;
- 2 оптоизолированных цифровых входа «сухой контакт»;
- 2 терминала для DS18B20/1-Wire;
- Ethernet LAN8720A 100 Мбит;
- RS485 MAX13487EESA с автонаправлением;
- сокет SIM800L 2G / SIM7600 4G (драйвер не реализован);
- I2C-разъём;
- USB Type-C на CH340C, кнопки RESET и BOOT.

## Характеристики

| Параметр | Значение |
| --- | --- |
| Микроконтроллер | ESP32-WROOM-32E, 4 МБ flash, Wi-Fi/Bluetooth |
| Реле | 2, GPIO2 / GPIO15, активный уровень **high**, 10 A 250 V |
| Входы | 2, GPIO36 / GPIO39, активный уровень **low** |
| Датчики | 2 × 1-Wire: GPIO33 / GPIO14, подтяжка 4.7 кОм |
| Ethernet | LAN8720A, 100 Мбит |
| RS485 | MAX13487EESA, TX GPIO32, RX GPIO35, автонаправление |
| GSM | сокеты SIM800L / SIM7600, UART GPIO34 / GPIO13 |
| I2C | SDA GPIO4, SCL GPIO16, подтяжка 3.3 кОм |
| USB | Type-C, CH340C |
| Питание | 9–22 В DC |
| Среда | PlatformIO + Arduino |

## Распиновка

| Сигнал | GPIO | Примечание |
| --- | --- | --- |
| Relay 1 | **2** | high = включено |
| Relay 2 | **15** | high = включено |
| Input 1 | **36** | low = активно, input-only |
| Input 2 | **39** | low = активно, input-only |
| TEPP1 / 1-Wire 1 | **33** | подтяжка 4.7 кОм к 3.3 В |
| TEPP2 / 1-Wire 2 | **14** | подтяжка 4.7 кОм к 3.3 В |
| RS485 TX | **32** | MAX13487EESA |
| RS485 RX | **35** | через 74LVC1G125 |
| Ethernet MDC | **23** | LAN8720A |
| Ethernet MDIO | **18** | LAN8720A |
| Ethernet CLK | **17** | 50 МГц output |
| Ethernet PHY | **0** | PHYAD0 |
| GSM RX | **34** | от модуля к ESP32 |
| GSM TX | **13** | от ESP32 к модулю |
| I2C SDA | **4** | разъём P8 |
| I2C SCL | **16** | разъём P8 |
| BOOT | **0** | кнопка S2 |

> **Важно.** Реле активны высоким уровнем: `output(n, 1)` включает реле. Входы активны низким: `input(n)` возвращает `0`, когда вход активен. GPIO36/39 — input-only с внешними подтяжками.

## Ethernet LAN8720A

| Параметр | Значение |
| --- | --- |
| Тип | LAN8720A |
| MDC | 23 |
| MDIO | 18 |
| CLK | 17, `ETH_CLOCK_GPIO17_OUT` |
| PHY address | 0 |
| POWER | не используется |

По умолчанию DHCP. Статический IP, маска, шлюз и DNS задаются в **Settings → Ethernet**. Ethernet включается в `vuesp.config.yaml` (`features.ethernet: true`, блок `hardware.ethernet`).

## Как устроен проект

- `vuesp.config.yaml` — плата, функции/события скриптов, сеть, Ethernet и меню;
- `config/modbus/map.yaml` — роль, пины RS485, coils/discretes, системные регистры и банк;
- `src/gpio/gpio.cpp` — порты 1-Wire (33/14) и кнопка BOOT (0); реле и входы обрабатываются в `src/device/device.cpp`;
- `src/device/device.cpp` — реле, входы, события `port_c/l/r`, функции `input()`/`output()`;
- `src/device/modbusBoard.cpp` — связка Modbus с реле и входами;
- `src/modbus/` — Modbus RTU slave, master-опрос, профиль `/tmp/modbus.bin`, банк регистров;
- `vue/json/dashboard.json` — плитки входов, реле, Ethernet и Modbus.

## Dashboard

| Плитка | Что показывает |
| --- | --- |
| `input.1`, `input.2` | входы: ON при активном (низком) уровне |
| `output.1`, `output.2` | реле: ON/OFF, кнопки управления |
| `ethernet` | IP-адрес Ethernet или `DOWN` |
| `modbus` | роль Modbus: `SLAVE`, `MASTER` или `OFF` |

## ScriptRunner

| Функция | Аргументы | Назначение |
| --- | --- | --- |
| `input(n)` | `n = 1..2` | сырой уровень входа: `0` = активен |
| `output(n)` | `n = 1..2` | состояние реле: `1` = включено |
| `output(n, state)` | `n = 1..2`, `state = 0/1` | включить (`1`) или выключить (`0`) реле |
| `ds(id)`, `dsCount()` | id / — | DS18B20 на TEPP1/TEPP2 |
| `mbRead(addr, type, count?)` | адрес, `DEF_MB_*` | прочитать банк или системный регистр |
| `mbWrite(addr, type, value, count?)` | адрес, тип, значение | записать банк; в master — очередь записи точки |
| `mbWritable(start, count, enabled?)` | диапазон | маска внешних записей (slave) или writable-точки (master) |
| `mbQuality(addr)` | адрес | `0` = OK, иначе качество точки (master) |
| `fade(gpio, value, time)`, `udp(peer, value)`, `udpData(type)` | — | PWM, UDP |

Типы банка — `DEF_MB_U16`, `S16`, `U32`, `S32`, `F32`, `BOOL`, `STR`, `RAW`.

События: `btn`, `btn_c`, `btn_l`, `btn_r` (кнопка BOOT), `port_c`, `port_l`, `port_r` (входы IN1–IN2, индекс 0–1), `time`, `udp`, `modbus_read`, `modbus_write`, `modbus_error`.

Пример: реле 1 повторяет вход 1.

```js
on('port_c', (index, value, count) => {
  if (index == 0) {
    output(1, input(1) ? 1 : 0);
  }
});
```

Запись банка и разрешение внешних записей:

```js
mbWritable(116, 16);

$u0 = 0;
on('time', () => {
  $u0 = $u0 + 1;
  mbWrite(100, DEF_MB_U16, $u0);
  log('bank', 100, $u0);
});
```

## Modbus RTU (slave и master)

RS485: **TX GPIO32**, **RX GPIO35**, MAX13487EESA с автонаправлением — отдельный DE не нужен. Slave и master взаимоисключающие, режим выбирается на `/device/modbus/`.

Параметры по умолчанию: **slave**, адрес `1`, `9600 8N1`. Доступны `4800/9600/19200` и чётность `None/Even/Odd`; стоп-биты `1/2`. Настройки хранятся в `ConfigStore` (`/tmp/config.bin`), профиль master — в `/tmp/modbus.bin`.

### Карта slave

| Тип | Адрес | Значение |
| --- | --- | --- |
| Coil | `0–1` | реле 1–2, R/W (активный высокий) |
| Discrete input | `0–1` | входы 1–2, `0` = активен |
| Holding / Input register | `0` | маска входов |
| Holding / Input register | `1` | маска реле |
| Holding / Input register | `8–10` | версия прошивки |
| Holding / Input register | `11–12` | uptime |
| Holding / Input register | `13` | Modbus-адрес |
| Holding / Input register | `14` | скорость |
| Holding / Input register | `15` | роль |
| Holding / Input register | `16` | последняя ошибка |
| Holding / Input register | `17–18` | запросы / ошибки |
| Holding / Input register | `19–20` | Unix time |
| Holding / Input register | `21` | сырые входы |
| Holding / Input register | `22` | сырые реле |
| Holding / Input register | `100–227` | универсальный банк |

Функции: `01`, `02`, `03`, `04`, `05`, `06`, `0F`, `10`. Системные регистры только читаются. Банк по умолчанию read-only; запись включается скриптом через `mbWritable(start, count)`. Broadcast-адрес `0`: запись применяется без ответа.

### Master

Профиль из устройств и точек (до 8 устройств и 64 точек). У точки есть `local` — адрес в банке, куда master кладёт значение; `local` подбирается автоматически при добавлении и проверяется на пересечения. Ошибки чтения не обнуляют значение: в банке остаётся последнее успешное, `mbQuality(local)` возвращает `ERROR`. Запись в writable-точку ставится в очередь и подтверждается ACK.

```js
mbWrite(local, DEF_MB_BOOL, 1);
```

Профиль хранится в `/tmp/modbus.bin`, переносится экспортом/импортом `.bin`. Значения точек доступны в банке и dashboard; скрипты читают их через `mbRead(local, ...)`.

## 1-Wire, I2C и GSM

- **1-Wire**: TEPP1 (GPIO33) и TEPP2 (GPIO14) опрашиваются одновременно; датчики доступны через `ds(id)` и `dsCount()`, а также в встроенном блоке Dallas на странице GPIO.
- **I2C**: SDA 4, SCL 16; готового драйвера нет, разъём можно использовать в собственных модулях.
- **GSM**: UART 34/13 и сокеты описаны, драйвер не реализован. Не подавайте питание на SIM800L без импульсного БП.

## Ограничения

- Реле и входы зафиксированы и не редактируются на странице GPIO;
- входы GPIO36/39 — input-only, без внутренней подтяжки;
- slave и master не работают одновременно (один UART);
- запись в банк извне — только после `mbWritable`;
- после `uploadfs` сбрасываются `/tmp/config.bin` и `/tmp/modbus.bin`; настройки Wi-Fi/Ethernet в EEPROM сохраняются.

## Сборка

```bash
cd vue
npm ci
npm run build-web

cd ..
~/.platformio/penv/bin/pio run
~/.platformio/penv/bin/pio run -t buildfs
```

## Полезные ссылки

- [KinCony KC868-A2 — 2 channel ESP32 4G relay board](https://www.kincony.com/esp32-4g-relay.html) — страница платы.
- [Схема KC868-A2](https://www.kincony.com/download/KC868-A2-schematic.pdf).
- [ESP32 I/O pin define (KinCony forum)](https://www.kincony.com/forum/showthread.php?tid=2691).
- [ESPHome config для KC868-A2](https://www.kincony.com/forum/showthread.php?tid=2692).
- [Arduino demo source](https://www.kincony.com/forum/forumdisplay.php?fid=43).
- [KCS v2 firmware guide](https://www.kincony.com/esp32-kcsv2-firmware.html), [видео-тур](https://youtu.be/-DexVHAxPUM).
- [ESPHome device page](https://devices.esphome.io/devices/kincony-kc868-a2/).

Фотографии платы и схемы в `github/images/kc868-a2/` взяты с сайта производителя (KinCony) и используются для карточки устройства.
