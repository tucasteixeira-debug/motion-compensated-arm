# Pigeon-inspired motion compensation for a robot arm

**The goal: a low-cost robot arm keeps its gripper level while the floor under it tilts.** One wrist joint does the work, and I build its control loop from the motor up.

<p align="center">
  <img src="docs/media/problem_sketch.svg" alt="Side view: an arm on a tilting floor; the wrist turns against the tilt so a ball in a dish on the gripper stays level" width="640">
  <br>
  <em>The goal (a sketch, not a result): the floor tilts, the wrist cancels it, the ball stays in the dish.</em>
</p>

> **Status, 26 December 2026.** The servo runs from my own C++ class on an ESP32, and its speed is measured against voltage. Nothing is stabilised yet. Next: a servo model checked on data it was not fitted to (February 2027).

## Results so far

| Question | Result | Data |
|---|---|---|
| How fast does the servo turn for a given voltage? | A straight line from 20 to 80 % duty: **2.39 V per rad/s**, against 2.38 estimated from the datasheet and 2.30 to 2.34 computed from [published models](https://github.com/Rhoban/bam) of the same servo | [run 2](esp32/07_direct_drive_run2/) |
| Where does that line end? | At about **97 % duty**. Above it the speed stops rising, while the servo still reports 100 % | [run 2](esp32/07_direct_drive_run2/) |
| Does my C++ class drive the servo like the plain C version? | **Within 1 %** from 40 to 96 % duty. At 20 % it is 3.1 % off, still unexplained | [run 3](esp32/08_servo_class/) |

<p align="center">
  <img src="docs/media/run3_vs_run2.png" alt="Three plots comparing run 3 with run 2: joint speed against duty, the difference in percent, and the duty the servo received when the class limits it to 97 percent" width="820">
  <br>
  <em>The C++ class against the plain C program on one bare servo, one run each. Right: the class cuts any request above 97 %, confirmed by the servo's own load register.</em>
</p>

## Why it matters

Robots are leaving flat floors. Walking shakes a humanoid's hand, and [holding it steady while walking is "far from solved"](https://arxiv.org/abs/2505.24198). Offshore gangways [cancel a ship's motion](https://repository.tudelft.nl/file/File_563caee9-8442-4e09-a295-cac35e87666d) so people can cross. A pigeon [holds its head still](https://doi.org/10.3389/fnins.2017.00551) while its body turns.

All of them sense the base, cancel its motion at the far end, and race against delay. This bench has the same problem on one joint and one axis, small enough to take apart. More in [`docs/about.md`](docs/about.md).

## How it works

```mermaid
flowchart LR
  IMU[Motion sensor] --> EST[Tilt estimate]
  EST --> CTRL[Controller on an ESP32]
  ENC[Joint angle] --> CTRL
  CTRL -->|motor voltage| SERVO[Wrist servo]
  SERVO --> GRIP[Gripper, dish and ball]
```

Three controllers will run on the same joint: the servo's **built-in loop**, **my own loop** in C++, and one **trained in simulation** on my measured servo model. The score is the tilt frequency at which the ball leaves the dish.

## Decisions

| Decision | What it buys | What it costs |
|---|---|---|
| Command the motor voltage, not the servo's position loop | No hidden ramp: the built-in loop limits every move to about 439 °/s² | I model the motor and write the safety stop myself |
| One joint, one axis | Every effect can be measured and explained | The gripper still shifts sideways |
| Judge with something outside the loop | A controller cannot mark its own work | An extra reference: a laser spot, the ball |

## Roadmap

| When | What will exist |
|---|---|
| Feb 2027 | Servo model checked on unseen data; my loop running on time |
| Mar 2027 | Three controllers on the bare servo, in one plot |
| May 2027 | The arm on the tilting floor, then carrying the ball |

## Repository

| | |
|---|---|
| [`esp32/`](esp32/) | C and C++ on the microcontroller, with each run's data and plot |
| [`PROGRESS.md`](PROGRESS.md) | One short note per milestone, including what failed |
| [`docs/`](docs/) | The problem in depth, with references |
| [`hardware/`](hardware/) | The SO-101 arm and its bring-up |
| [`sim/`](sim/) | Kinematics and simulation exercises |

## About

I'm David Teixeira, a master's student in Mechanical Engineering (Robotics and Mechatronics) at KU Leuven. I started this project with almost no embedded or C++ experience, to connect the control theory from my degree to a robot that runs. An AI assistant is my tutor and reviewer; it also writes the plotting scripts and corrected versions of my code. The decisions and the hardware tests are mine.
