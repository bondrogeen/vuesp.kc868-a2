# vuesp.kc868-a2

Прошивка Vuesp **6.8.1** для платы **KinCony KC868-A2 V2.3**: 2 реле, 2 опто-входа, 2 терминала 1-Wire, Ethernet LAN8720, RS485 Modbus RTU slave/master и локальный веб-интерфейс.

## Возможности

- 2 реле 10 A 250 V (NO/COM/NC) на GPIO2 / GPIO15, **активный высокий**;
- 2 оптоизолированных входа на GPIO36 / GPIO39, **активный низкий**;
- 2 независимых терминала 1-Wire: GPIO33 и GPIO14 (DS18B20 на обеих шинах);
- Ethernet LAN8720A: MDC 23, MDIO 18, CLK 17, PHY 0; DHCP или статический IP;
- RS485 MAX13487EESA с автонаправлением (TX 32, RX 35), Modbus RTU;
- сокет GSM (пины описаны, драйвер не реализован), I2C-разъём (SDA 4, SCL 16);
- dashboard: 2 входа, 2 реле, Ethernet и Modbus;
- ScriptRunner: GPIO-порты `$p2`/`$p15` (реле) и `$p36`/`$p39` (входы), `ds()`, `mbRead()`, `mbWrite()`, `mbWritable()`, `mbQuality()`.

## Документация

Распиновка, Ethernet, RS485, карта Modbus, банк регистров, ScriptRunner и ограничения — в [DOCS.md](./DOCS.md).

## Плата и окружение

- PlatformIO env: `esp32` (`esp32dev`, `espressif32@7.0.1`).
- Конфигурация: `vuesp.config.yaml`, карта Modbus: `config/modbus/map.yaml`.
- Web UI: `vue/`, Vue 3.5 + Vite 6 + `vuesp-components@6.2.6`.
- Файловая система: LittleFS, веб-сборка попадает в `data/www`.

## Сборка

```bash
cd vue
npm ci
npm run build-web

cd ..
~/.platformio/penv/bin/pio run
~/.platformio/penv/bin/pio run -t buildfs
```
