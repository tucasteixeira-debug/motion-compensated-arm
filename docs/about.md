# About this project

**SO-101: closing the loop.** A €200 open-source robot arm misses its
placement target by some fraction of a millimetre. This project measures
that miss with an independent camera rig and works out where it comes
from. It then asks an engineering question: at which level of control is
it cheapest to win the precision back? There are three places to close a
loop on this arm: inside the servo (its own position loop, where only the
gains can be changed), on a microcontroller (my own loop in C, talking to
the servo over its serial bus), and outside the arm (the rig cameras,
which see where the gripper really is). Each can fix different things at
a different cost. The error budget is the diagnosis; it decides which
level to attack, and the result is the repeatability before and after.

## The objective

Measure the placement repeatability of the SO-101, a 5-joint arm with a
gripper (six STS3215 servos), independently of the arm's own sensors;
split that miss into its mechanical and control shares, predicted first
and then measured; characterise what the servo's own loop and my own
loop on an ESP32 can and cannot fix; then close the loop at the level
the budget points to, and quantify the improvement before and after.
One imitation-learning policy, trained before and after the fix, shows
whether the precision underneath changes its success rate. No
repeatability has been measured yet.

## Why this project

Physical AI — robots that combine perception, learning, and real-world
action — is what pulls me toward this space in the first place. It's
genuinely fast-moving right now: real commercial deployments already
exist, not just demos — Ambi Robotics and Pickle Robot announced the
first fully commercial truck-unloading-to-palletizing integration in
mid-2026, Agility Robotics' Digit runs in live Amazon warehouses, and
Boston Dynamics' Atlas is deployed at Hyundai. Humanoid platforms are
moving from lab demonstrations toward real pilots too — Figure AI's
robots have been tested on BMW's factory floor — though it's an honest,
mixed picture rather than a clean success story: that same pilot
reportedly ran at a fraction of human speed at first and needed a
hardware redesign along the way. Market-size projections for the space
vary by several times over depending which analyst you ask, which says
more about how unsettled the space still is than about its actual size.

Separately from the market picture, there's a specific, concrete gap
this project fills. The individual pieces it combines already exist on
their own:

- **ISO 9283-style repeatability of low-cost arms, with external ground
  truth.** PyRobot's test of the LoCoBot arm [1] measured 0.33–0.58 mm
  per pose with motion capture (10 cycles per pose), and HELENE [2], a
  3D-printed six-axis arm, measured 0.87 mm on a coordinate measuring
  machine. A low-cost capstan-drive arm [6] measured 0.29–0.59 mm with a
  dial indicator, rising with speed, and discussed backlash and
  compliance only qualitatively. None of them splits the error into its
  sources.
- **Servo-level backlash of the STS3215**, the SO-101's own servo. An
  open-source test stand [3] measured 0.62° unloaded and 1.30° under a
  load of about 0.3 kgf.
- **A benchmark of learned policies on the SO-101** [4]. Most failed
  trials came from execution (unstable grasps, repetition loops) rather
  than perception, but no hardware quantities were measured.

I found no published multi-source error budget for an arm in this
class, and no closed-loop correction with before/after numbers. There
isn't even a public repeatability figure for a stock SO-101: a question
asking for one in the official hardware repository is unanswered [5]. That's a real, specific, citable hole, not a market
claim.

I want to build genuine ability to work in this space and with this
technology — not stake out a specific lane within it yet, just get
real, hands-on capability and understanding.

## Who I am, and what this project trains

I'm David, a master's student in Mechanical Engineering (Robotics &
Mechatronics) at KU Leuven, after a bachelor's at IST Lisbon. Before
this project I had worked on a pneumatic soft snake robot and, during an
internship at Siemens, built
[describe2model](https://github.com/tucasteixeira-debug/describe2model),
a framework linking control logic with physical models.

When I started, the strongest thing I had was the way I think: an
academic formation that taught me to reason through a problem carefully.
But I was honest with myself about what I lacked. I didn't yet have the
maturity this field asks for, in many different ways: practical skills,
knowledge, parts of the academic formation itself, AI and machine
learning, simulation, and the experience of making a real system work.
This project is my attempt to close at least part of that gap, by taking
ownership of one hardware and software project from the first screw to
the final number.

It works on me at several levels at once:

1. **Academic.** Forward and inverse kinematics, and the physics and
   mathematics behind how the robot actually moves, worked through with
   university courses as my reference: Georgia Tech ECE 4560, MIT 6.4210
   *Robotic Manipulation* and Lynch & Park's *Modern Robotics*.
2. **My own questions.** A free space to dig into whatever I'm curious
   about, even when the question feels silly. For example: how can one
   piece of hardware (a computer) command another (a servo) just because
   I typed something on a keyboard? Following that question took me
   through software, the operating system, serial communication and the
   packets on the servo bus.
3. **Coding.** Python and the MuJoCo simulator, C on an ESP32
   microcontroller now, and C++ later.
4. **Hardware integration.** Designing and building the independent
   measurement rig, integrating its cameras into the whole build, and
   making the hardware and the software work together as one system.
5. **Design thinking.** Going from requirements to specifications, ideas,
   trade-offs and finally a solution, and being able to defend each
   decision. The rig, the test protocol and the level at which the loop
   is closed are all chosen this way.

Along the way, AI agents act as my tutor and reviewer: they ask me
questions, make me explain my reasoning and catch my mistakes.

## What I'm building toward

This project is deliberately structured to force real skills in, by
necessity, rather than studying them in isolation beforehand:

- **Full-stack technical maturity** — electronics, Linux, embedded
  systems, CAD, and control theory, each pulled in exactly when the
  build genuinely needs it
- **Conceptual fluency across the stack** — computer architecture,
  communication protocols, operating systems and the kernel, electronics,
  and embedded control systems — not just the high-level robotics/ML
  layer sitting on top of them
- **A mature, deliberate AI-assisted workflow** — using agents and
  Claude Code for real automation (build-log generation, recurring
  tasks), not ad hoc prompting
- **Real design judgment** — making and defending actual engineering
  decisions (measurement-rig design, the eventual intervention, task
  geometry) under real constraints, not following a prescribed path
- **An honest, dated build log** — this repo itself, written as the
  project happens rather than curated afterward
- **A genuine springboard** — a rigorous, portfolio-grade result
  relevant to physical-AI work, and a plausible foundation for further
  graduate research

## Where I'm starting from

Going in, my conceptual understanding across almost all of these areas
is close to zero — not just hands-on skill, but the underlying concepts
themselves: AI and machine learning, computer architecture, operating
systems, and most of Linux. I have some real prior exposure to embedded
control systems and electronics from earlier coursework, but it's
limited, not a strong foundation to build the rest from. The gap between
that starting point and what full-stack physical-AI work actually
demands is the real subject of this log, not something to smooth over.

## How I'm approaching it

One integrated build, not a series of separate exercises — every area
above gets pulled in only once the project genuinely needs it, learned
by doing rather than pre-studied. The measure of success isn't a flashy
end result; it's whether the engineering underneath it — the debugging,
the design choices, the honest dead ends — actually holds up.

## References

1. A. Murali et al., "PyRobot: An Open-source Robotics Framework for
   Research and Benchmarking", arXiv:1906.08236, 2019, §4.2.
   <https://arxiv.org/abs/1906.08236>
2. Herbst, Suppelt, Schäfer, Chadda, Kupnik, "HELENE: Six-Axis
   Accessible Open-Source 3D-Printed Robotic Arm for Research and
   Education", *Hardware* 3(3):7, 2025. <https://www.mdpi.com/2813-6640/3/3/7>
3. B. Kotov, "An open-source test stand for backlash measurement in
   low-cost UART servo motors", *HardwareX* 26, e00767, 2026.
   <https://doi.org/10.1016/j.ohx.2026.e00767>
4. Y. Yu, X. Qiu, "Benchmarking Vision-Language-Action Models on SO-101:
   Failure and Recovery Analysis", arXiv:2606.08881, 2026.
   <https://arxiv.org/abs/2606.08881>
5. TheRobotStudio/SO-ARM100, issue #181, "What positional repeatability
   should I expect from a stock SO-ARM101".
   <https://github.com/TheRobotStudio/SO-ARM100/issues/181>
6. Chebly, Little, Perera, Abedeen, Suzuki, Kim, "Strong, Accurate,
   and Low-Cost Robot Manipulator", arXiv:2507.15693, 2025.
   <https://arxiv.org/abs/2507.15693>
