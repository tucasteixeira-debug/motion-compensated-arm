# esp32/

My own C code on an ESP32 microcontroller, talking to a spare Feetech STS3215 servo on the bench. This is levels A and B of the project: first characterising the servo's own position loop, later replacing it with a loop of my own. I write the C code by hand, one step at a time.

## Projects

Each folder is one ESP-IDF project (Espressif's framework for the ESP32), numbered in the order I built them.

| Folder | What it does | In the repo |
|---|---|---|
| `00_toolchain_test` | The ESP-IDF hello-world example, built and flashed to check the toolchain | local only |
| [`01_hello`](01_hello/) | First C program: an 8-bit counter that wraps from 255 to 0 | yes |
| `02_gpio_timing` | A square wave on GPIO 33 from a periodic timer, measured on a logic analyser | local only |
| `03_uart_loopback` | The UART (serial port) set up and checked in loopback on the logic analyser | local only |
| [`04_servo_ping`](04_servo_ping/) | Sends PING to the servo, reads and prints its reply; torque off on the BOOT button | yes |

[`components/feetech/`](components/feetech/) is shared code for the servo's packet protocol. For now it holds one function, `feetech_checksum`, which computes the last byte of every packet. `04_servo_ping` uses it.

## Wiring

- ESP32 GPIO 33 → board TX, GPIO 32 → board RX, GND → GND.
- The servo is powered and connected through a Waveshare bus servo board, with both jumper caps on A (header mode, not USB).
- Servo: ID 1, 1 Mbaud, on its own 12 V supply.

## How to build

With ESP-IDF 6.1 installed and its environment loaded (`. ~/esp/esp-idf/export.sh`):

```
cd esp32/04_servo_ping
idf.py build
idf.py -p PORT flash monitor
```

`PORT` is the ESP32 board's serial port. `build/` folders are not tracked.

## Status

The servo answers PING (`FF FF 01 02 00 FC`) and has moved from packets written in my own C code. The version of `04_servo_ping` that uses the `feetech` component builds but has not been flashed yet. Next: read the servo's position back over the bus, then record step responses at three gain settings.
