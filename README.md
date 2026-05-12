# XY-MD01 Set ID Tool

Small ESP32/Arduino utility for changing an XY-MD01 RS485 Modbus sensor address from ID `1` to ID `2`.

This is safe to publish because it is a standalone hardware utility, not the full Laser+ HMI product.

## Hardware

- ESP32 or ESP32-S3
- RS485 transceiver
- XY-MD01 temperature/humidity sensor

## Default Pins

```cpp
#define RS485_RX_PIN 15
#define RS485_TX_PIN 16
#define RS485_ENABLE_PIN 6
```

Adjust these values in `XY_MD01_SET_ID2.ino` for your board.

## Safety

Only connect the XY-MD01 sensor you want to re-address. Do not run this on a shared RS485 bus with multiple devices using the same address.

## Ownership

Copyright (c) Ihor Zhvakin. All rights reserved.
