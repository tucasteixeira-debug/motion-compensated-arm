# Progress: milestone notes

I started this project with almost no experience in embedded code, control or machine learning, and use it to close that gap on real hardware. Notes are written per milestone in the engineer's loop: what was specified, the hunch, the result, what failed and what it changed.

[How it started (autumn 2026)](docs/archive/progress_autumn_2026.md)

---

### 2026-12 · My own code drives the motor

**Spec.** Bypass the servo's built-in loop, command the motor voltage directly, and know which speed each voltage gives. Then rebuild the program as a C++ class without changing the result: within 2 %.

**Hunch.** Speed rises in a straight line with voltage, minus a little lost to friction.

**Result.**
- The line holds from 20 to 80 % duty: 2.39 V per rad/s, with 0.15 V lost to friction. The estimate from the datasheet is 2.38.
- The C++ class gives the same speeds within 1 % from 40 to 96 % duty, over 1,560 readings with none missed.

<p align="center">
  <img src="docs/media/run3_vs_run2.png" alt="Speed against duty for the C program and the C++ class, their difference, and the class limiting the duty to 97 percent" width="760">
</p>

**What did not fit.**
- Above about 97 % duty the speed stops rising, although the servo reports 100 %. The cause is not proven, so the class limits itself to 97 %.
- At 20 % duty the two runs differ by 3.1 %. The servo received the right duty, so I suspect friction. Not tested yet.

**What it changed.** Speed cannot show whether the limit works, because the servo flattens out at the same point. The servo's load register can, so that became the check.

**Next.** How long the motor takes to reach its speed, and a model checked on a run it has not seen.

---

### 2026-12 · The pivot

**Before.** In November I designed, printed and set up a two-camera rig to measure how precisely the SO-101 places its gripper.

**What changed.** In December I changed the problem: the arm must keep its gripper level while the floor under it tilts.

**Why.** The rig measured a problem without a task. A miss of a fraction of a millimetre means little until a task needs that precision. A tilting floor gives a physical task with a clear failure (a ball in a dish on the gripper rolls out), and real counterparts:
- a pigeon holding its head still while its body moves;
- the arm of a legged robot such as Spot holding its hand fixed while the body sways;
- cranes and arms on ships, against wave motion;
- camera gimbals.

It also leaves room for control, estimating the tilt from a motion sensor, and a controller learned in simulation.

**What carries over.** The bench work on a spare servo from my own C code on an ESP32, the forward kinematics of the arm, and the habit of predicting a number before measuring it.
