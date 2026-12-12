# About this project

**Pigeon-inspired motion compensation for a robot arm.** The goal: a low-cost open-source robot arm keeps its gripper level while the floor under it tilts. There is no stabilisation result yet.

## Why a gripper must stay level on a moving base

Hold a full cup while walking across the deck of a rocking boat. Your body tilts with the boat, but your wrist turns the other way, so the cup stays level.

A robot arm has the same problem. Any rotation of its base passes along the chain of joints to the gripper unless one joint undoes it: the arm must sense the tilt and turn a joint by the opposite angle, fast. Any delay lets the tilt through.

## Where the same problem appears

**Pigeons.** On a moving platform, a pigeon's body turns while its head stays almost perfectly still against rotation, using its balance organ and a neck reflex. Vision mainly helps against translation [1].

**Legged and humanoid arms.** The legs move the body; the hand must not follow. Spot's *Arm Freeze* example holds the hand fixed in the world while the body moves [2]. On a humanoid, SEEC trains a controller to cancel the disturbance from the lower body: a physics model computes the compensating torque in simulation, and the learned controller is trained to reproduce it [3]. My third controller has a similar shape: physics model in training, learned controller on the hardware.

**Tracked rescue robots.** The base pitches and jolts over rubble while the arm works. EMMa combines feedforward, for the motion it can predict, with feedback for the rest [4].

**Offshore arms and booms.** The ship rolls; the load must stay still relative to the turbine or platform. Planning for arms on ships is an established research topic [5]. STL's Neptune arm, built to carry people or equipment, compensates for the vessel's motion; a full-scale prototype was tested onshore in 2017 [6]. A patent on stabilising the end of a long boom asks for a tracker at 250 Hz or more, preferably 1,000 Hz [7]. It also warns that filtering the measurement adds delay, and the end-effector may then oscillate [8].

**Beating-heart surgery.** The heart moves faster than the roughly 1 Hz a human hand can track [9]. A handheld robotic instrument moves with the tissue, so the surgeon works as if it were nearly still. It proved sensitive to delay, and an extended Kalman filter that compensates for the delay restored its performance [10].

**Camera gimbals** keep the image level while the mount moves.

The physics is shared: sense the motion, estimate it despite noise, and correct before the delay makes the correction useless.

## This project

This is the one-joint, one-axis version, on the SO-101: a 5-joint arm with a gripper, driven by six Feetech STS3215 hobby servos. Those servos make it hard in instructive ways: a position loop hidden inside each servo, a built-in speed ramp, gear play and delay on the serial bus.

## The approach

I work in an engineer's loop:

1. **Specify** what "level enough" means for the task: the ball must stay in the dish.
2. **Build** the simplest controller that could meet it.
3. **Measure** it against the spec, with judges outside the loop: a laser on the gripper drawing on the wall, the ball, and a camera on the gripper. The loop's own sensor will always report "level", so it cannot be the judge.
4. **When it falls short**, form a hypothesis about why (delay? friction? a poor estimate of the tilt?), check just that, fix it, and iterate.

Three controllers run on the same wrist joint, with everything else identical, so the comparison means something:

- the servo's own built-in loop;
- my own real-time loop on an ESP32 microcontroller, fed by a motion sensor;
- a controller trained in simulation on a model of the servo that I identify from measured data.

My own loop is climbed only as far as the problem forces: proportional–derivative control first, then feedforward from the sensed tilt, then a Kalman filter, then a fix for delay, and model predictive control only if the logs show the motor at its limit.

## Who is building it

I'm David Teixeira, a master's student in Mechanical Engineering (Robotics and Mechatronics) at KU Leuven, after a bachelor's at IST Lisbon. Before this I worked on a pneumatic soft snake robot and, during an internship at Siemens, built [describe2model](https://github.com/tucasteixeira-debug/describe2model). I started this project with almost no experience in embedded code, control or machine learning and am using it to close that gap on real hardware. AI tools act as my tutor and reviewer.

The first version of this project (autumn 2026) built a camera rig to measure the arm's placement precision; it is kept in [`archive/`](archive/).

## References

1. L. M. Theunissen, N. F. Troje, "Head Stabilization in the Pigeon: Role of Vision to Correct for Translational and Rotational Disturbances", *Frontiers in Neuroscience* 11, 2017. <https://doi.org/10.3389/fnins.2017.00551>
2. Boston Dynamics, Spot SDK, "Arm Freeze Hand in Body / World" example. <https://dev.bostondynamics.com/python/examples/arm_freeze/readme>
3. J. Jang et al., "SEEC: Stable End-Effector Control with Model-Enhanced Residual Learning for Humanoid Loco-Manipulation", 2025. <https://arxiv.org/abs/2509.21231>
4. Y. Wang et al., "EMMa: End-Effector Stability-Oriented Mobile Manipulation for Tracked Rescue Robots", 2026. <https://arxiv.org/abs/2604.08292>
5. P. J. From et al., "Motion planning and control of robotic manipulators on seaborne platforms", *Control Engineering Practice* 19(8), 2011. <https://doi.org/10.1016/j.conengprac.2011.04.007>
6. E. Maslin, "A Robotic Reach in Offshore Wind", *Marine Technology News*, 2022. <https://www.marinetechnologynews.com/news/robotic-reach-offshore-624371>
7. US 12,073,150 B2, Fastbrick IP, 2024. <https://patents.google.com/patent/US12073150B2/en>
8. US 12,175,164 B2, Fastbrick IP, 2024. <https://patents.google.com/patent/US12175164B2/en>
9. S. G. Yuen et al., "Robotic Force Stabilization for Beating Heart Intracardiac Surgery", MICCAI 2009. <https://doi.org/10.1007/978-3-642-04268-3_4>
10. S. G. Yuen et al., "Robotic Motion Compensation for Beating Heart Intracardiac Surgery", *Int. J. Robotics Research* 28(10), 2009. <https://pmc.ncbi.nlm.nih.gov/articles/PMC2860971>
