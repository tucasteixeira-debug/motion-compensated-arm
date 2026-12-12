# Pigeon-inspired motion compensation for a robot arm

**The goal: a low-cost robot arm keeps its gripper level, and keeps carrying, while the floor under it tilts.** The idea comes from the way a pigeon holds its head still: sense the motion and cancel it fast, here with a motion sensor and one joint. I borrow the problem and the reflex idea, not the biology. I am building the reflex three ways on the same wrist joint:
- the servo's own built-in loop;
- my own real-time loop in C++ on a microcontroller;
- a controller trained in simulation on a model of the servo that I identify from data.

Then I push each one until the ball in a dish on the gripper rolls out.

<p align="center">
  <img src="docs/media/so101_pair_assembled_front.jpg" alt="The SO-101 leader and follower arms" width="480">
  <br>
  <em>[To be replaced by Clip 3: the gripper camera's view, the servo's own loop against mine, side by side.]</em>
</p>

> **Status (11 Dec 2026):** arms built and teleoperating. A spare servo runs on my own C code on an ESP32: a full position read takes 0.33 ms, and the servo updates its position about every 1.0 ms. **No stabilisation result yet**: the first milestone (servo model and timed loop) is due February 2027.

## The problem

Keeping a tool or a camera steady on a moving base is a real problem in several places:
- **arms on legged robots:** Spot's arm can hold its hand fixed in the world while its body moves;
- **robots and cranes on ships**, against wave motion;
- **camera and sensor gimbals** on vehicles.

Birds solved it long ago. Pigeons on a moving platform keep their head almost perfectly level against rotation, using their balance organ and a neck reflex.

This project is the one-joint version of that problem, on a low-cost open-source arm with hobby servos. Those servos make it hard in instructive ways: a hidden position loop, a built-in speed ramp, gear play and delay. The questions are engineering ones. How level can the gripper stay? What limits it? Which approach gets past that limit with the least complexity?

## Why this is hard

- **Knowing the tilt in real time.** The command is late, and no real system knows its disturbance's command. Accelerometers are fooled by the arm's own swinging and gyroscopes drift, hence an estimator. (Ships carry motion reference units for this.)
- **Bandwidth is a delay problem.** A perfect correction that comes τ late leaves 2·sin(π·f·τ) of the tilt. At 100 ms it stops helping at 1.67 Hz; at 20 ms, at 8.3 Hz. (A boom-stabilising patent asks for tip tracking at 250 Hz, preferably 1,000 Hz.)
- **The actuator.** As in any cheap geared arm, the rotor's inertia times the gear ratio squared dominates. The motor's time constant is about 23–49 ms (datasheet estimate), plus friction and gear play, so it is identified from data first.
- **Choosing the controller**, with a fair comparison: the built-in loop at its best settings. (Humanoid arms now mix physics models and learning.)
- **The arm's own movement is a second disturbance.** The encoders see it, so it can be cancelled early. (Tracked rescue robots do this for their base.)
- **The setup.** The floor must carry the arm: a see-saw near the centre of mass. (Offshore arms are tested on ship-motion simulators.)
- **Judging honestly.** The loop's own sensor always says "level", so the judges are outside. (Industrial robots are checked with external trackers.)

This bench is one joint and one axis: the same physics in miniature, measured, not a claim of equivalence with the systems above. ([Sources](docs/about.md#references))

## The approach

1. **Specify** what "level enough" means for the task (the ball must stay in the dish).
2. **Build** the simplest controller.
3. **Measure** it against that spec, with judges the controller cannot fool: a laser on the gripper drawing on the wall, the ball, the gripper camera.
4. **When it falls short,** form a hypothesis about why (delay? friction? the estimate of the tilt?), check just that, fix it, and iterate.

My own loop is climbed only as far as the problem forces: proportional–derivative control, then feedforward from the sensed tilt, then a Kalman filter, then a delay fix, and model predictive control only if the logs show the motor at its limit.

## Milestones

| | When | What exists |
|---|---|---|
| G1 | Feb 2027 | The servo identified from data and checked on a run it was not fitted to; my loop running on time on the ESP32 |
| G2 | Mar 2027 | Three controllers on the bare servo, on one plot |
| G3 | May 2027 | The arm on the tilting floor, the motion sensor and my estimator; how far each controller keeps the ball in |
| G4 | May 2027 | The carry: the arm moves the ball from A to B while the floor tilts more and more, filmed through the gripper camera |

## Key decisions

From February, each will be recorded with the plot that decided it in `DECISIONS.md`. The first ones:

| Decision | Why |
|---|---|
| One joint, three controllers, everything else identical | Only then does the comparison mean anything |
| My loop runs on a microcontroller, not the laptop | Delay is what lets the tilt through, so the loop's timing must be measured and owned |
| Cancel the tilt directly (feedforward), not learn its rhythm | The tilt is sensed, so there is no need to wait for the error it causes |
| Judges outside the loop (laser, ball, camera) | The loop's own sensor will always report "level" |

## Who is building it

David Teixeira, master's student in Mechanical Engineering (Robotics and Mechatronics) at KU Leuven, after a bachelor's at IST Lisbon. Before this: a pneumatic soft snake robot (microcontroller and pneumatics), and an internship at Siemens where I built [describe2model](https://github.com/tucasteixeira-debug/describe2model). I started this project with almost no experience in embedded code, control or machine learning. I built it to close that gap myself, on real hardware, making the choices and trade-offs along the way. It is also something I enjoy a lot. AI tools act as my tutor and reviewer.

## Where to find what

| | |
|---|---|
| Milestone notes: what was specified, tried, failed and changed | [`PROGRESS.md`](PROGRESS.md) |
| The problem, real-world cases and references | [`docs/about.md`](docs/about.md) |
| Decisions, each with its plot | `DECISIONS.md` (from February) |
| C and C++ on the ESP32 | [`esp32/`](esp32/) |
| Simulation and study exercises | [`sim/`](sim/) |
| Platform and bring-up | [`hardware/`](hardware/) |
