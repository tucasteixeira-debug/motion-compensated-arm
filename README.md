# Pigeon-inspired motion compensation for a robot arm

**A robot arm should keep doing its job while the ground under it moves.** This project builds that ability at small scale. A low-cost arm stands on a floor that tilts back and forth; one wrist joint has to keep the gripper level, so a ball in a dish on the gripper stays put while the arm carries it. I build the wrist's reflex three ways and push each one until the ball rolls out.

<p align="center">
  <img src="docs/media/problem_sketch.svg" alt="Side view: an arm on a tilting floor; the wrist turns against the tilt so a ball in a dish on the gripper stays level" width="720">
  <br>
  <em>Figure 1. The problem in one picture (a sketch, not a result).</em>
</p>

> **Status (12 Dec 2026): no stabilisation result yet.** The arms are built and teleoperating. A spare servo runs from my own C code on an ESP32. The motor model is derived on paper, and its first bench test (speed against voltage) is next. First milestone: February 2027.

## The real-world problem

Robots are leaving flat factory floors, and the bases they stand on move.

- **Humanoid and legged robots.** Walking shakes the hand. A 2025 paper titled "Hold My Beer" calls stabilising a full cup during walking "far from solved": the legs need slow, robust control, while the hand needs fast, precise control [1]. Other groups train controllers to cancel the disturbance from the lower body [2] or to keep a tray level while a humanoid walks [3].
- **Offshore.** People and cargo have to cross from a rolling ship to a fixed wind turbine. Motion-compensated gangways measure the ship's motion and cancel it with six hydraulic cylinders, so the walkway stays still relative to the turbine [4]. A patent on stabilising the tip of a long boom asks for tracking at 250 Hz or more, preferably 1,000 Hz, and warns that filtering the measurement adds delay and can make the tip oscillate [5].
- **Surgery.** A beating heart moves faster than a surgeon's hand can follow, about 1 Hz [6]. One research instrument moves with the tissue, and it needed a Kalman filter to make up for its own delay [7].
- **Pigeons.** On a moving platform, a pigeon's body turns while its head stays almost perfectly still against rotation, through its balance organ and a neck reflex [8]. That is where the title comes from: I borrow the problem and the reflex idea, not the biology.

All four share one structure: **sense the base's motion, cancel it at the far end, and do it before the delay spoils the correction.**

**What this bench is, honestly.** It is one joint and one axis, with hobby servos that cost about $22 each. It cancels rotation only: the gripper still shifts 1 to 2.6 cm as the floor tilts 2° to 5°, and one joint cannot fix that. The tilt is a clean, repeated motion, not waves or footsteps. So this is not a small version of those systems. It is the same physics, measured on hardware I can take apart: delay, estimation and a difficult actuator.

## What I am building

```mermaid
flowchart LR
  IMU[Motion sensor on the gripper] --> EST[Estimator: tilt angle]
  ENC[Joint encoders] --> CTRL
  EST --> CTRL[Controller on an ESP32]
  CTRL -->|motor voltage| SERVO[Wrist servo]
  SERVO --> GRIP[Gripper, dish and ball]
```

Three controllers run on the same wrist joint, with everything else identical:

1. **the servo's own built-in loop**, at its best settings;
2. **my own real-time loop** in C++ on the ESP32, commanding the motor voltage directly;
3. **a controller trained in simulation**, on a model of the servo that I identify from data.

The result will be one number per controller: the tilt frequency at which the ball leaves the dish.

## Main challenges, and what each one teaches

| Challenge | Why it is hard | What I work through |
|---|---|---|
| Knowing the tilt in real time | Accelerometers are fooled by the arm's own swinging; gyroscopes drift | Sensor fusion, a Kalman filter |
| Delay | A perfect correction that comes τ late still leaves 2·sin(π·f·τ) of the tilt. At 100 ms it stops helping at 1.67 Hz; at 20 ms, at 8.3 Hz | Real-time embedded code, timing measured on a logic analyser |
| The actuator | The rotor's inertia, times the gear ratio squared, dominates the joint; friction and gear play add to it | Motor physics, identifying a model from data |
| Choosing the controller | Each step up costs complexity, and the comparison must be fair | Feedback, feedforward, a learned controller, trade-offs |
| The arm's own motion | Carrying the ball moves the other joints, which tilts the gripper too | Kinematics, cancelling a known disturbance early |
| The setup | A hobby servo must tilt the floor with the whole arm on it | Statics and dynamics, simple mechanical design |
| Judging honestly | The controller's own sensor always reports "level" | Outside judges: a laser on the wall, the ball, a camera |

## How I work

Engineering, not a research paper. Each step goes round the same loop:

1. **Specify** what "good enough" means, as a number.
2. **Derive it by hand** in my notebook, and write down what I expect before measuring.
3. **Build the simplest thing** that could meet the spec.
4. **Measure** against the spec, with a judge outside the controller.
5. **When it misses,** form one hypothesis (delay? friction? the tilt estimate?), check only that, fix it, and go round again.

Complexity is added only when the simple version visibly fails. AI tools act as my tutor and reviewer: they question my derivations and help find errors. The decisions and the reasoning are mine.

## Decisions and their cost

| Decision | Instead of | What it buys | What it costs |
|---|---|---|---|
| One joint, one axis | Stabilising the whole arm in 3D | Depth: every effect can be measured and explained | Translation is not cancelled |
| My loop on a microcontroller | Python on the laptop over USB | Timing I can measure and own | Everything written in C and C++ myself |
| Command the motor voltage directly | Tuning the servo's built-in loop | No hidden ramp or lag | I must model the motor and write my own safety stop |
| Cancel the sensed tilt directly | Learning the tilt's rhythm over many cycles | Works on motion that never repeats | Depends on a good tilt estimate |
| Hobby servos already on the arm | Torque-controlled actuators | Cheap, and hard in instructive ways | No current or torque control |
| Changing the project in December | Finishing the autumn camera rig | A task with a clear failure, and room for control | The autumn's rig work set aside ([archive](docs/archive/)) |

## What exists so far

- **Timing from my own C code on the ESP32:** one position read takes 0.33 ms; the servo refreshes its position about every 1.0 ms; a periodic timer averages 500.035 µs for a 500 µs target ([`esp32/`](esp32/)).
- **The servo's own loop, measured:** it shapes every move with a ramp of about 439 °/s², so a 175° step takes 1.26 s. That ramp is the main reason for building my own loop.
- **A motor model, derived by hand and not yet tested:** from datasheet values it predicts 125 °/s at half voltage, not 135, because friction uses up about 0.8 V. It also predicts a reaction time of 23 to 49 ms.
- **Not working yet:** everything in Figure 1. The 100 ms delay of the built-in loop is an estimate, not a measurement.

## Milestones

| | When | What exists |
|---|---|---|
| G1 | Feb 2027 | The servo identified from data and checked on a run it was not fitted to; my loop running on time |
| G2 | Mar 2027 | Three controllers on the bare servo, on one plot |
| G3 | May 2027 | The arm on the tilting floor with the motion sensor and my estimator; how far each controller keeps the ball in |
| G4 | May 2027 | The carry: the ball moved from A to B while the floor tilts more and more, filmed from the gripper |

Milestone notes, including what failed, go in [`PROGRESS.md`](PROGRESS.md).

## About me

I'm David Teixeira, a master's student in Mechanical Engineering (Robotics and Mechatronics) at KU Leuven, after a bachelor's at IST Lisbon. My degree gave me mechanics, dynamics and control theory. It left a gap between those and a robot that runs: this project is how I close it.

- **What I am building up here:** real-time embedded C and C++, identifying a model from data, estimation, classical control on real hardware, and one controller trained in simulation.
- **Not in this project:** perception, navigation, planning for the whole arm, and torque control. A first imitation-learning policy is optional.
- **Where I am heading:** control and estimation on real machines, with learned controllers on top where they earn their place. Legged and humanoid robots interest me most.

Before this: a pneumatic soft snake robot (I built its microcontroller unit and pneumatics), and an internship at Siemens, where I built [describe2model](https://github.com/tucasteixeira-debug/describe2model).

## Where to find what

| | |
|---|---|
| Milestone notes | [`PROGRESS.md`](PROGRESS.md) |
| The problem and its references in depth | [`docs/about.md`](docs/about.md) |
| C and C++ on the ESP32 | [`esp32/`](esp32/) |
| Simulation and study exercises | [`sim/`](sim/) |
| The arm, wiring and bring-up | [`hardware/`](hardware/) |

## References

1. Y. Li et al., "Hold My Beer: Learning Gentle Humanoid Locomotion and End-Effector Stabilization Control", 2025. <https://arxiv.org/abs/2505.24198>
2. J. Jang et al., "SEEC: Stable End-Effector Control with Model-Enhanced Residual Learning for Humanoid Loco-Manipulation", 2025. <https://arxiv.org/abs/2509.21231>
3. A. Huang et al., "SteadyTray: Learning Object Balancing Tasks in Humanoid Tray Transport via Residual Reinforcement Learning", 2026. <https://arxiv.org/abs/2603.10306>
4. D. J. Cerda Salzmann, "Ampelmann: Development of the Access System for Offshore Wind Turbines", PhD thesis, TU Delft, 2010. <https://repository.tudelft.nl/file/File_563caee9-8442-4e09-a295-cac35e87666d>
5. US patents [12,073,150](https://patents.google.com/patent/US12073150B2/en) and [12,175,164](https://patents.google.com/patent/US12175164B2/en), Fastbrick IP, 2024.
6. S. G. Yuen et al., "Robotic Force Stabilization for Beating Heart Intracardiac Surgery", MICCAI 2009. <https://doi.org/10.1007/978-3-642-04268-3_4>
7. S. G. Yuen et al., "Robotic Motion Compensation for Beating Heart Intracardiac Surgery", *Int. J. Robotics Research* 28(10), 2009. <https://pmc.ncbi.nlm.nih.gov/articles/PMC2860971>
8. L. M. Theunissen, N. F. Troje, "Head Stabilization in the Pigeon: Role of Vision to Correct for Translational and Rotational Disturbances", *Frontiers in Neuroscience* 11, 2017. <https://doi.org/10.3389/fnins.2017.00551>
