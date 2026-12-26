# 07_direct_drive_run2: speed against voltage, with the supply logged (21 Dec 2026)

**Question.** Run 1 bent away from a straight line near full power. Does the supply sag, or does the drive stop adding voltage?

**Setup.** One bare STS3215 (12 V version) driven from an ESP32 in direct drive (mode 2). 14 duty levels going up from 20 to 100 %, then 10 coming down, 1.2 s each, sampled every 2 ms: 14,400 readings, none missed. Voltage is duty × supply voltage (register 62). Speed is the slope of the position after the first 0.2 s.

**Result.**

| | |
|---|---|
| Slope, 20 to 80 % duty | 2.39 V per rad/s (2.38 estimated from the datasheet) |
| Voltage lost to friction | 0.15 V |
| Supply | 12.3 V at every level, no sag |
| Speed at 96, 98 and 100 % duty | 4.95, 5.01 and 5.01 rad/s |

![Supply voltage, speed against voltage, and the end of the line](run2_speed_voltage.png)

The supply does not sag. The drive stops adding voltage at about 97 % duty, while the servo's load register still reports 100 %.

**Limits.**
- One servo, one run, no load on the horn.
- The cause of the 97 % limit is not proven: the motor driver or the servo's firmware could both do it.
- Coming down is 0.5 to 2.3 % faster than going up. Probably warming; temperature was not logged.
- The slope still contains any friction that grows with speed.

**Files.** `main/hello_world_main.c` (program), `run2.txt` (monitor log with the data), `plot_run2.py` (fit and figure; written with an AI assistant).
