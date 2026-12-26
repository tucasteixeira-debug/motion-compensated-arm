# 08_servo_class: the servo behind a C++ class (26 Dec 2026)

**Question.** Does the C++ class drive the servo exactly like the plain C program of run 2, and does its duty limit work?

**Setup.** Same servo and direct drive as run 2. 13 duty levels from 20 to 100 %, 1.2 s each, one reading every 10 ms: 1,560 readings, none missed. The class is told to allow at most 97 % duty.

**Result.**
- From 40 to 96 % duty the speeds are within 1 % of run 2. The spec was 2 %.
- At 20 % duty the speed is 3.1 % higher (0.987 against 0.958 rad/s). **This misses the spec.** The servo received the right duty, so friction is the first suspect. Not tested.
- Asked for 98 and 100 %, the class answers `limited` and the servo's load register shows 97 %.

![C++ class against plain C: speeds, difference, and the duty limit](run3_vs_run2.png)

Speed cannot show that the limit works, because this servo stops speeding up at about 97 % anyway. The load register can.

**Still missing in the class.** Reverse direction, the sign of the speed, a read timeout short enough for a 2 ms loop, and reading the mode back after setting it.

**Files.** `main/servo.h` (the class), `main/main.cpp` (the test), `run3.txt` (monitor log with the data), `plot_run3.py` (figure). I designed and wrote the class step by step; an AI assistant wrote `set_mode`, the final corrected versions of both files, and the plotting script.
