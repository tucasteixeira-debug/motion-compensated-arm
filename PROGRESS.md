# Progress: milestone notes

I started this project with almost no experience in embedded code, control or machine learning, and use it to close that gap on real hardware. Notes are written per milestone in the engineer's loop: what was specified, the hunch, the result, what failed and what it changed.

[How it started (autumn 2026)](docs/archive/progress_autumn_2026.md)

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
