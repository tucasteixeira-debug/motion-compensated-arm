# hardware/

The physical platform, and what is added to it for the stabilisation work.

## Platform

The SO-101 is an open-source leader/follower arm pair built around Feetech STS3215-family bus servos. The leader is moved by hand to demonstrate a task, and the follower reproduces it.

| Part | Purpose | Status |
|---|---|---|
| SO-101 leader and follower (SO-ARM101 Pro servo kit, 3D-printed frames, USB bus driver boards) | The arms; the follower's wrist joint is the one stabilised | Built, calibrated, teleoperating |
| Spare Feetech ST3215-C047 (12 V, 30 kg) | Bench servo: every controller is tried on it before it touches the arm | In use on the bench |
| ESP32-WROOM-32 dev board | Runs my own real-time loop, talking to the servo over its serial bus | In use: [`esp32/`](../esp32/) |
| Waveshare Bus Servo Adapter (A) | Connects the ESP32's UART to the servo bus (jumpers on A); with jumpers on B it is the leader's USB board | In use |
| ICM-20948 motion sensor (gyroscope and accelerometer) | Senses the tilt of the base | Ordered, not yet in hand |
| OV9732 USB camera module | Gripper camera: an outside view of how level the gripper stays | On hand, to be mounted |
| 5 V laser diode | Mounted on the gripper, draws its angle on the wall: an outside angle check | Ordered, not yet in hand |
| 8-channel logic analyser | Checks timing and the bytes on the serial bus | In use |

## Bring-up status

| Step | Status |
|---|---|
| Follower arm motor IDs | ✅ Done: IDs 1–6 assigned (2026-09) |
| Leader arm motor IDs | ✅ Done: IDs 1–6, matched to joints by gear ratio (2026-09) |
| Mechanical assembly | ✅ Done: both arms (2026-10) |
| Calibration (`lerobot-calibrate`) | ✅ Done: both arms, 6/6 joints each (2026-10) |
| Teleoperation | ✅ Working: follower copies the leader at 59.1 Hz (target 60 Hz) |
| Stable port names | ✅ Done: fixed names from each board's USB serial number, via a udev rule (2026-10) |
| Bench servo from my own C code | ✅ Position read in 0.33 ms; step responses recorded (2026-11) |
| Motion sensor, gripper camera, laser | Next |

### Software for teleoperation

Calibration and teleoperation use LeRobot (Hugging Face's robotics framework), installed separately and not copied into this repo. The setup I used in 2026-09 (check LeRobot's own docs for current steps):

```bash
conda create -n lerobot python=3.12
conda activate lerobot
conda install ffmpeg -c conda-forge
git clone https://github.com/huggingface/lerobot.git
cd lerobot
pip install -e ".[feetech]"
```

It needs Python 3.12 or newer; with 3.10, which some older SO-101 guides give, the install fails.

## Notes worth knowing if you're building one

- **A lit power LED does not prove a driver board works.** Power delivery and USB-to-bus data relay are separate circuits, and one can fail while the other works. Test any new board with one known-good servo before trusting it.
- **Label each servo the moment its ID is written.** The follower's six servos are physically identical, and the ID is invisible once written.
- **The leader arm's servos are not interchangeable.** They use three different gear ratios across the joints (1/191, 1/345, 1/147).
- **`/dev/ttyACM#` numbering changes across reconnects.** Re-run `lerobot-find-port` rather than assuming a fixed port. With the ports swapped, teleoperation drives the leader and leaves the follower limp.
- **If servos beyond a certain ID stop answering, suspect the cable after the last one that answers.** On both of my arms, a connector pin in the servo 2 → 3 cable had broken and had to be re-soldered.

The autumn 2026 measuring rig (two cameras on a printed frame) is no longer part of the project; its design files are in [`docs/archive/rig/`](../docs/archive/rig/).
