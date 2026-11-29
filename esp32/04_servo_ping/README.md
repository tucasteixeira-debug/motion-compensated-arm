# 04_servo_ping

Talks to one Feetech STS3215 servo (ID 1) over UART2 at 1 Mbaud, from my own C code on an ESP32.

What it does:
1. Sets up UART2 on GPIO 33 (TX) and GPIO 32 (RX), 8N1.
2. Once per second: clears the receive buffer, sends a PING packet (`FF FF 01 02 01 FB`), waits up to 20 ms for the reply and prints the bytes it got. A healthy servo answers `FF FF 01 02 00 FC`.
3. When the BOOT button (GPIO 0) is pressed, it sends a torque-off packet and stops.

The checksum of the torque-off packet is computed at run time by the shared [`feetech`](../components/feetech/) component.

Build and flash (ESP-IDF environment loaded):

```
idf.py build
idf.py -p PORT flash monitor    # PORT = the ESP32 board's serial port
```

The project name is still `hello_world`, inherited from the ESP-IDF example it started from. Wiring and the other projects: [`../README.md`](../README.md).
