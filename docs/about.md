# About this project

**Pigeon-inspired motion compensation for a robot arm.** The goal: a low-cost open-source robot arm keeps its gripper level while the floor under it tilts. There is no stabilisation result yet.

## Why a gripper must stay level on a moving base

Hold a full cup while walking across the deck of a rocking boat. Your body tilts with the boat, but your wrist turns the other way, so the cup stays level.

A robot arm has the same problem. Any rotation of its base passes along the chain of joints to the gripper unless one joint undoes it: the arm must sense the tilt and turn a joint by the opposite angle, fast. Any delay lets the tilt through.

## Where the same problem appears

**Pigeons.** On a moving platform, a pigeon's body turns while its head stays almost perfectly still against rotation, using its balance organ and a neck reflex. Vision mainly helps against translation [1].

**Legged and humanoid arms.** The legs move the body; the hand must not follow. "Hold My Beer" calls stabilising a full cup while walking "far from solved": legs need slow, robust control, the hand fast, precise corrections [2]. SteadyTray trains a humanoid to keep a tray level and the objects on it upright [3]. SEEC computes the compensating torque with a physics model in simulation and trains the controller to reproduce it [4]. My third controller has a similar shape: physics model in training, learned controller on the hardware. Spot's *Arm Freeze* example holds the hand fixed in the world while the body moves [5].

**Tracked rescue robots.** The base pitches and jolts over rubble while the arm works. EMMa combines feedforward, for the motion it can predict, with feedback for the rest [6].

**Offshore.** The Ampelmann gangway lets people cross from a rolling ship to a wind turbine: a sensor measures the deck's motion and six hydraulic cylinders cancel it [7]. STL's Neptune arm does this with a long articulated arm; a full-scale prototype was tested onshore in 2017 [8]. Planning for arms on ships is an established research topic [9]. Patents on stabilising the end of a long boom ask for a tracker at 250 Hz or more, preferably 1,000 Hz, and warn that filtering the measurement adds delay, after which the end-effector may oscillate [10].

**Beating-heart surgery.** The heart moves faster than the roughly 1 Hz a human hand can track [11]. A handheld robotic instrument moves with the tissue, so the surgeon works as if it were nearly still. It proved sensitive to delay, and an extended Kalman filter that compensates for the delay restored its performance [12].

**Camera gimbals** keep the image level while the mount moves.

The physics is shared: sense the motion, estimate it despite noise, and correct before the delay makes the correction useless.

## What this bench is, honestly

It is one joint and one axis, on an SO-101: a 5-joint arm with a gripper, driven by hobby servos that cost about $22 each. It cancels rotation only: the gripper still shifts 1 to 2.6 cm as the floor tilts 2° to 5°, and one joint cannot fix that. The tilt is a clean, repeated motion, not waves or footsteps. So this is not a small version of those systems. It is the same physics, measured on hardware I can take apart: delay, estimation and a difficult actuator.

## The approach

I specify what "level enough" means, derive it by hand, build the simplest controller that could meet it, and measure it with judges outside the loop: a laser on the wall, the ball, a camera. When it misses, I test one hypothesis at a time.

Three controllers share the same wrist joint: the servo's own loop, my own real-time loop on an ESP32, and one trained in simulation on a servo model I identify from data. My loop starts as proportional–derivative control. Feedforward from the sensed tilt, a Kalman filter, a fix for delay and model predictive control are added only if the logs call for them. 
## Main challenges

| Challenge | Why it is hard | What I work through |
|---|---|---|
| Knowing the tilt in real time | Accelerometers are fooled by the arm's own swinging; gyroscopes drift | Sensor fusion, a Kalman filter |
| Delay | A perfect correction that comes τ late still leaves 2·sin(π·f·τ) of the tilt. At 100 ms it stops helping at 1.67 Hz; at 20 ms, at 8.3 Hz | Real-time embedded code, timing measured on a logic analyser |
| The actuator | The rotor's inertia, times the gear ratio squared, dominates the joint; friction and gear play add to it | Motor physics, identifying a model from data |
| Choosing the controller | Each step up costs complexity, and the comparison must be fair | Feedback, feedforward, a learned controller, trade-offs |
| The arm's own motion | Carrying the ball moves the other joints, which tilts the gripper too | Kinematics, cancelling a known disturbance early |
| The setup | A hobby servo must tilt the floor with the whole arm on it | Statics and dynamics, simple mechanical design |
| Judging honestly | The controller's own sensor always reports "level" | Outside judges: a laser on the wall, the ball, a camera |

## Decisions and their cost

| Decision | Instead of | What it buys | What it costs |
|---|---|---|---|
| One joint, one axis | Stabilising the whole arm in 3D | Depth: every effect can be measured and explained | Translation is not cancelled |
| My loop on a microcontroller | Python on the laptop over USB | Timing I can measure and own | Everything written in C and C++ myself |
| Command the motor voltage directly | Tuning the servo's built-in loop | No hidden ramp or lag | I must model the motor and write my own safety stop |
| Cancel the sensed tilt directly | Learning the tilt's rhythm over many cycles | Works on motion that never repeats | Depends on a good tilt estimate |
| Hobby servos already on the arm | Torque-controlled actuators | Cheap, and hard in instructive ways | No current or torque control |
| Changing the project in December | Finishing the autumn camera rig | A task with a clear failure, and room for control | The autumn's rig work set aside ([archive](archive/)) |

## Who is building it

I'm David Teixeira, a master's student in Mechanical Engineering (Robotics and Mechatronics) at KU Leuven, after a bachelor's at IST Lisbon. Before this I worked on a pneumatic soft snake robot and, during an internship at Siemens, built [describe2model](https://github.com/tucasteixeira-debug/describe2model). I started this project with almost no experience in embedded code, control or machine learning and am using it to close that gap on real hardware. AI tools act as my tutor and reviewer.

The first version of this project (autumn 2026) built a camera rig to measure the arm's placement precision; it is kept in [`archive/`](archive/).

## References

1. L. M. Theunissen, N. F. Troje, "Head Stabilization in the Pigeon: Role of Vision to Correct for Translational and Rotational Disturbances", *Frontiers in Neuroscience* 11, 2017. <https://doi.org/10.3389/fnins.2017.00551>
2. Y. Li et al., "Hold My Beer: Learning Gentle Humanoid Locomotion and End-Effector Stabilization Control", 2025. <https://arxiv.org/abs/2505.24198>
3. A. Huang et al., "SteadyTray: Learning Object Balancing Tasks in Humanoid Tray Transport via Residual Reinforcement Learning", 2026. <https://arxiv.org/abs/2603.10306>
4. J. Jang et al., "SEEC: Stable End-Effector Control with Model-Enhanced Residual Learning for Humanoid Loco-Manipulation", 2025. <https://arxiv.org/abs/2509.21231>
5. Boston Dynamics, Spot SDK, "Arm Freeze Hand in Body / World" example. <https://dev.bostondynamics.com/python/examples/arm_freeze/readme>
6. Y. Wang et al., "EMMa: End-Effector Stability-Oriented Mobile Manipulation for Tracked Rescue Robots", 2026. <https://arxiv.org/abs/2604.08292>
7. D. J. Cerda Salzmann, "Ampelmann: Development of the Access System for Offshore Wind Turbines", PhD thesis, TU Delft, 2010. <https://repository.tudelft.nl/file/File_563caee9-8442-4e09-a295-cac35e87666d>
8. E. Maslin, "A Robotic Reach in Offshore Wind", *Marine Technology News*, 2022. <https://www.marinetechnologynews.com/news/robotic-reach-offshore-624371>
9. P. J. From et al., "Motion planning and control of robotic manipulators on seaborne platforms", *Control Engineering Practice* 19(8), 2011. <https://doi.org/10.1016/j.conengprac.2011.04.007>
10. US patents [12,073,150](https://patents.google.com/patent/US12073150B2/en) and [12,175,164](https://patents.google.com/patent/US12175164B2/en), Fastbrick IP, 2024.
11. S. G. Yuen et al., "Robotic Force Stabilization for Beating Heart Intracardiac Surgery", MICCAI 2009. <https://doi.org/10.1007/978-3-642-04268-3_4>
12. S. G. Yuen et al., "Robotic Motion Compensation for Beating Heart Intracardiac Surgery", *Int. J. Robotics Research* 28(10), 2009. <https://pmc.ncbi.nlm.nih.gov/articles/PMC2860971>
