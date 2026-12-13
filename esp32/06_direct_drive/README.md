# 06_direct_drive: speed against voltage (bench session 3, 13 Dec 2026)

**Question.** With the servo's own position loop taken out, what speed does each voltage give? That is the steady-state piece of the motor model, needed for the servo model (session 15), the simulator and the feedforward in my own loop.

**Setup.** Bare STS3215 (12 V version) on the Waveshare Bus Servo Adapter (A), jumpers on A, ESP32 UART2 (TX 33, RX 32) at 1 Mbaud. Mode 2 (PWM open loop, register 33); duty written to register 44 (0–1000 = 0–100 %, bit 10 = reverse). Six levels of 1.2 s (20, 40, 60, 80, 100 %, then 40 % reverse), position, speed and load read every 2.00 ms. Then 40 % once and 5 s of silence on the wire. Speed is taken from the slope of the unwrapped position over the last 1 s of each level.

**Result** (12 V assumed; register 62 not logged):

| Duty | Measured (counts/s) | Predicted (counts/s) |
|---|---|---|
| 20 % | 615 | 440 |
| 40 % | 1,308 | 1,100 |
| 60 % | 1,996 | 1,755 |
| 80 % | 2,660 | 2,415 |
| 100 % | 3,225 | 3,070 |

![speed line](run1_speed_line.png)

- Steady state, joint side: ω = (V − V₀) / K_e. From the 20 % and 80 % points: **K_e ≈ 2.3 V·s/rad** (datasheet estimate 2.38) and **V₀ ≈ 0.24 V**, a friction current of about 53 mA against the datasheet's 180 mA no-load current. Less friction than predicted: the no-load current is measured at full speed and includes the servo's own electronics.
- **No servo watchdog within 5 s:** after 5 s of silence it still ran at the 40 % speed.
- **Lock = 1:** mode 2 is kept in RAM only; after a power cycle the servo reads mode 0 again.

**Open.**
- The 100 % point bends below the line (viscous drag, supply sag or a duty limit?).
- After reversing from full speed, the servo did not answer for about 1.5 s while still turning.
- The supply voltage was not logged, so a 4 % steeper slope cannot be split between K_e and V.
- A straight line cannot separate viscous friction from K_e.

**Files.** `main/hello_world_main.c` (the program), `run1.txt` (monitor log), `run1.csv` (data only), `plot_run1.py` (slopes, K_e, V₀ and the plot), `run1_speed_line.png`.
