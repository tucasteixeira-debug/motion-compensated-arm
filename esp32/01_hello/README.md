# 01_hello

My first C program on the ESP32: an 8-bit counter that starts at 250, goes up by one every second and wraps from 255 to 0, because eight bits cannot hold 256.

Build and flash (ESP-IDF environment loaded): `idf.py build`, then `idf.py -p PORT flash monitor`, where `PORT` is the board's serial port.

It started from the ESP-IDF hello-world example, so the project is still named `hello_world`.
