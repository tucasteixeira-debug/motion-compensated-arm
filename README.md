# SO-101: Closing the Loop

A €200 open-source robot arm misses its placement target by some fraction of a millimetre. This project measures that miss with an independent camera rig and works out where it comes from. It then asks an engineering question: at which level of control is it cheapest to win the precision back? The diagnosis decides where to close the loop, and the result is the arm's repeatability before and after.

**Jump to:** [What it is](#what-this-project-is) · [Why](#why-it-exists) · [Who](#who-is-building-it) · [Done so far](#what-has-been-done) · [Key decisions](#key-decisions) · [Next](#what-comes-next) · [Method](#method) · [Where to find what](#where-to-find-what)

<p align="center">
  <img src="docs/media/so101_pair_assembled_front.jpg" alt="The SO-101 leader and follower arms, assembled" width="480">
  <br>
  <em>The SO-101 pair: the leader (moved by hand) and the follower (the arm being measured).</em>
</p>

> **Status (2026-11-29):** both arms are assembled, calibrated and teleoperating, and the full 3D forward kinematics is validated in simulation. The first prototype of the measuring rig has been set up next to the arm. On the embedded bench, a spare servo answers and moves from my own C code on an ESP32 microcontroller. **No repeatability has been measured yet.**

## What this project is

The SO-101 is a 5-joint arm with a gripper, driven by six Feetech STS3215 servos and built by The Robot Studio and Hugging Face for the LeRobot framework. It has become a standard low-cost platform for learning robot manipulation.

When it misses, the miss has several possible sources: mechanical (backlash, the free play in gears and joints, and compliance, the bending of parts under load), control (how the servos are tuned) and, when a learned policy drives the arm, the policy itself. An error budget splits the total miss into these shares, so that the fix goes where the error actually is.

There are three places to close a loop on this arm:
- **A, inside the servo:** its own position loop. Only its gains can be changed; it costs nothing.
- **B, on a microcontroller:** my own loop in C on an ESP32, reading and commanding the servo over its serial bus.
- **C, outside the arm:** the rig cameras, which see where the gripper really is.

Each level sees a different part of the error. The servo's sensor sits on its output shaft, so levels A and B are blind to everything after it: play at the horns and brackets, bending of the links, slop in the gripper. Only level C sees the tip itself, but it is the slowest and the most expensive.

The objectives:
1. Measure the placement repeatability of the SO-101 with ground truth independent of the arm's own sensors.
2. Decompose that miss into its mechanical and control shares, predicted first and then measured.
3. Characterise the control levels: the servo's own loop (step responses, a fitted joint model) and my own loop on an ESP32 (with a timing budget for the serial bus).
4. Close the loop at the level the budget points to, with repeatability measured before and after.
5. Train one imitation-learning policy (a controller learned from human demonstrations) before and after the fix, to see whether the precision underneath changes its success rate.

## Why it exists

I found no published figure for how precisely a stock SO-101 places an object; a question asking for it in the official hardware repository is still unanswered. Published work on arms in this class reports one repeatability number without splitting it, gives backlash for the servo alone, or blames failures on execution without measuring any hardware quantity.

I found no published comparison, with numbers on one arm, of what each control level buys and what it costs. The same question faces anyone building on cheap actuators: is it better to tune the servo, write your own controller or add a camera? The prior work and its citations are in [`docs/about.md`](docs/about.md#why-this-project).

## Who is building it

I'm David, a master's student in Mechanical Engineering (Robotics & Mechatronics) at KU Leuven, after a bachelor's at IST Lisbon. Before this I worked on a pneumatic soft snake robot and, during an internship at Siemens, built [describe2model](https://github.com/tucasteixeira-debug/describe2model). I started this project near zero in much of the stack it needs, and I am using it to take ownership of one hardware and software system from the first screw to the final number. AI agents act as my tutor and reviewer.

More on my motivation and starting point: [`docs/about.md`](docs/about.md).

## What has been done

<p align="center">
  <img src="docs/media/rig_v4_prototype_setup.jpg" alt="First prototype of the two-camera measuring rig next to the SO-101 follower arm" width="480">
  <br>
  <em>First prototype of the measuring rig (23 Nov 2026): two cameras watch the gripper tip from the side and the front.</em>
</p>

The arms are built and teleoperating, and the forward kinematics is checked against the official MuJoCo model. The two-camera rig was designed from written requirements, printed and set up next to the arm; its first views showed what the next iteration must fix (lighting on white plastic, the webcam's working distance, a placement reference). On the bench, my own C code on an ESP32 sends packets to a spare servo, reads its reply and moves it.

The project is split into gates. Each ends in a result that can be shown, so the project is complete up to whichever gate it reaches.

| Gate | Target date | Result | Status |
|---|---|---|---|
| Groundwork | Sep–Oct 2026 | Arms assembled and calibrated; servo bus understood; forward kinematics validated in simulation | ✅ Done |
| Embedded bench | Nov 2026 on | A spare servo driven from my own C code on an ESP32 (packets sent, reply read back) | In progress |
| G1 First measured miss | Dec 2026 | Scripted motion to one pose, 30 cycles, measured by the camera rig; repeatability per ISO 9283, with a written prediction first | Next |
| G2 Anatomy | Feb 2027 | Where the miss comes from, predicted vs measured; a fitted model of the joint; a timing budget for the bus; a baseline learned policy | Planned |
| G3 Closing the loop | Mar 2027 | The level chosen from the budget; repeatability before and after; my own loop vs the servo's loop on the bench | Planned |
| G4 | Apr 2027 | The same policy after the fix; write-up | Planned |
| Stretch | later | ROS 2 driver | Only if time remains |

The dated record, with numbers and figures: [`PROGRESS.md`](PROGRESS.md).

## Key decisions

| Decision | Why | More |
|---|---|---|
| Measure with an independent camera rig, not the arm's own sensors | The servo stops when its own encoder reads the goal, so it reports "arrived" by construction | [`hardware/rig/`](hardware/rig/) |
| Measure the tip relative to tags fixed to the table | Repeatability needs only positions relative to a fixed reference, and the tags absorb small camera shifts | [`PROGRESS.md`](PROGRESS.md) |
| Write the servo code by hand, in C on a microcontroller | My own loop (level B) needs timing I control and understand down to the bytes on the bus | [`esp32/`](esp32/) |
| Test on a spare servo on the bench before the arm | Gain changes and new modes are tried where a mistake cannot damage the arm | [`esp32/`](esp32/) |
| Choose where to close the loop from the budget | Each level fixes different errors at a different cost; the measured anatomy decides | [Method](#method) |
| Scripted motion first, a learned policy last | A policy adds its own variance; the hardware's share must be known first | [`experiments/`](experiments/) |

## What comes next

- **December 2026, Gate 1:** a noise test of the rig itself, then the first measured miss: 30 cycles to the test pose, with a written prediction first.
- **December 2026, bench:** read the servo's position back over the bus and record its step responses at three gain settings.
- **February 2027, Gate 2:** the anatomy of the miss, predicted against measured, with a fitted joint model, a timing budget for the bus and a baseline learned policy.

## Method

The same arm, measured in five steps:
1. **Scripted motion:** a fixed, non-learned move repeated to one pose. This gives the miss.
2. **Bench tests on a spare servo:** step responses, a fitted joint model, the bus timing, and my own loop against the servo's.
3. **The anatomy:** each source's share, predicted from the bench and the kinematics, then measured on the arm.
4. **Close the loop** at the level the budget points to, and measure the repeatability before and after.
5. **One learned policy**, trained before and after the fix.

If the error sources are roughly independent, their variances add and each share can be estimated by subtraction. That independence is an assumption to check against the data.

Rules I hold myself to:
- Precision is never judged with the arm's own encoders or cameras, only with the separate rig.
- Repeatability is reported per ISO 9283, the industrial standard for robot performance tests: RP = l̄ + 3S over repeated cycles to the same pose.
- Every measured number gets a written prediction first; the gap is part of the result.
- Each derivation is checked against the official SO-101 model in the MuJoCo simulator before it is trusted on the arm.

Honest limits: my own loop runs through a serial bus, not inside the motor driver, so its speed will be modest. Bench results predict the arm only through a model, and every prediction is checked on the arm.

Tools: Python and MuJoCo, C on an ESP32 now, C++ later. I use university courses as references (Georgia Tech ECE 4560, MIT 6.4210, Lynch & Park's *Modern Robotics*); how I learn is described in [`PROGRESS.md`](PROGRESS.md#how-i-learn-method-and-references).

## Where to find what

| If you want… | Go to |
|---|---|
| What has been done, with dates, numbers and figures | [`PROGRESS.md`](PROGRESS.md), newest first |
| The motivation, the prior work with full citations, and my background | [`docs/about.md`](docs/about.md) |
| The physical platform, its bring-up and the measuring rig | [`hardware/`](hardware/) |
| My C code on the ESP32 and the servo bench | [`esp32/`](esp32/) |
| The experimental conditions and, later, their results | [`experiments/`](experiments/) |
| Study exercises (derived by hand, coded, checked in simulation) | [`sim/exercises/`](sim/exercises/) |
| Simulation setup (MuJoCo, the official SO-101 model) | [`sim/`](sim/) |
| Code for the real arm, measurement and analysis | [`src/`](src/) |

```
.
├── README.md          you are here
├── PROGRESS.md        dated log: achieved, studied, still open
├── docs/              about.md, figures in media/, the report later
├── hardware/          platform, bring-up status, measuring rig
├── esp32/             C code on the ESP32: the servo bench
├── sim/               MuJoCo setup and study exercises
├── experiments/       one folder per condition (01–05)
└── src/               project code
```

Every folder has its own README saying what is in it and what state it is in.

## The report

Not written yet. It will live in [`docs/`](docs/) and be linked here once the measurements exist. It will follow the method: the miss, the bench, the anatomy, the loop closed and its effect, and the policy before and after.

## How this log is written

I draft the log entries from my private working notes with an AI-assisted workflow (Claude Code and a custom documentation skill). I review and approve each entry by hand before it is committed.
