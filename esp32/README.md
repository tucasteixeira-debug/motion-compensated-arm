# esp32/

My own C and C++ code on an ESP32 microcontroller, talking to a spare Feetech STS3215 servo on the bench. Here I first characterise the servo's own position loop, then build the real-time loop that keeps the gripper level. I write the code step by step, with an AI assistant as reviewer; where it wrote a corrected version, the folder's README says so.

## Projects

Each folder is one ESP-IDF project (Espressif's framework for the ESP32), numbered in the order I built them. Folders marked "local only" are not in the repo yet.

| Folder | What it shows | Key number |
|---|---|---|
| [`01_hello`](01_hello/) | First C program: an 8-bit counter | Wraps from 255 to 0 |
| `02_gpio_timing` (local only) | A square wave on GPIO 33 from a periodic timer, measured on a logic analyser | 500.035 µs average half-period for a 500 µs target; jitter at the analyser's 0.04 µs resolution |
| `03_uart_loopback` (local only) | The UART (serial port) sending `0x55` to itself, the bits seen on the analyser | 8.66 µs per bit measured at 115,200 baud, 8.68 µs predicted |
| [`04_servo_ping`](04_servo_ping/) | PING to the servo, reply read back and printed; torque off on the BOOT button | Reply `FF FF 01 02 00 FC`; round trip 0.28 ms |
| `05_step_response` (local only) | Position read, timed and recorded during a commanded step | Position read 0.33 ms; the servo updates its position about every 1.0 ms; a 1,996-count step takes 1.26 s, limited by the servo's built-in ramp (about 5,000 counts/s²) |
| [`06_direct_drive`](06_direct_drive/) | The servo's own loop bypassed: motor voltage commanded directly, first run | No servo watchdog seen in 5 s of silence |
| [`07_direct_drive_run2`](07_direct_drive_run2/) | Speed against voltage at 14 duty levels, supply voltage logged | 2.39 V per rad/s; speed stops rising at about 97 % duty |
| [`08_servo_class`](08_servo_class/) | The same test through a C++ class that limits the duty | Within 1 % of run 2 from 40 to 96 % duty |

[`components/feetech/`](components/feetech/) is shared code for the servo's packet protocol. For now it holds one function, `feetech_checksum`, which computes the last byte of every packet. The servo projects from `04` on use it.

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

The spare servo runs from my own C++ class with the motor voltage commanded directly. Next: how fast the motor reaches its speed, a model checked on a run it was not fitted to, then my own loop on a fixed period.
