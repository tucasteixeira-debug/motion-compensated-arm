# Run 1 (13 Dec 2026): direct drive, speed against duty.
# Reads run1.txt (the monitor log), keeps the data lines, unwraps the position,
# takes the speed of each level from the slope of position over its last 1 s,
# and plots the measured line against the prediction.
import numpy as np
import matplotlib.pyplot as plt

COUNTS_TO_RAD = 2 * np.pi / 4096      # one turn = 4096 counts
V_SUPPLY = 12.0                        # assumed: register 62 was not logged in run 1

# 1. keep only the data lines: duty,time_us,pos,vel_raw,load_raw
rows = []
with open("run1.txt", "rb") as f:
    for raw in f:
        line = raw.replace(b"\x00", b"").decode(errors="ignore").strip()
        parts = line.split(",")
        if len(parts) == 5 and parts[0].lstrip("-").isdigit():
            rows.append([int(p) for p in parts])
data = np.array(rows)
duty, t_us, pos = data[:, 0], data[:, 1], data[:, 2]
valid = pos != 65535                   # 65535 = a read that failed

np.savetxt("run1.csv", data, fmt="%d", delimiter=",",
           header="duty_0.1pct,time_us,pos,vel_raw,load_raw", comments="")

# 2. one speed per forward level
levels = [200, 400, 600, 800, 1000]
speeds = []
for lev in levels:
    m = (duty == lev) & valid
    t = t_us[m] / 1e6
    p = pos[m].astype(float)
    step = np.diff(p)
    step[step > 2048] -= 4096          # crossed the seam 4095 -> 0 going down
    step[step < -2048] += 4096         # crossed the seam 0 -> 4095 going up
    p_unwrapped = np.concatenate([[p[0]], p[0] + np.cumsum(step)])
    late = t - t[0] > 0.2              # skip the first 200 ms (still accelerating)
    slope = np.polyfit(t[late], p_unwrapped[late], 1)[0]
    speeds.append(abs(slope))
    print(f"duty {lev/10:5.1f} %: {abs(slope):7.1f} counts/s")

speeds = np.array(speeds)
volts = np.array(levels) / 1000 * V_SUPPLY
omega = speeds * COUNTS_TO_RAD

# 3. line through the 20 % and 80 % points: omega = (V - V0) / Ke
slope = (omega[3] - omega[0]) / (volts[3] - volts[0])
Ke = 1 / slope
V0 = volts[0] - omega[0] / slope
print(f"Ke = {Ke:.2f} V.s/rad   V0 = {V0:.2f} V   i_f = {V0/4.44*1000:.0f} mA")

# 4. plot: measured, fitted line, prediction (Ke 2.38, V0 0.80)
v = np.linspace(0, 12.5, 100)
plt.plot(volts, omega, "o", label="measured (position slope)")
plt.plot(v, np.clip((v - V0) / Ke, 0, None), "-",
         label=f"line 20-80 %: Ke={Ke:.2f}, V0={V0:.2f} V")
plt.plot(v, np.clip((v - 0.80) / 2.38, 0, None), "--",
         label="prediction: Ke=2.38, V0=0.80 V")
plt.xlabel("applied voltage = duty x 12 V (assumed) [V]")
plt.ylabel("joint speed [rad/s]")
plt.title("STS3215 direct drive, run 1 (13 Dec 2026)")
plt.grid(True)
plt.legend()
plt.savefig("run1_speed_line.png", dpi=120)
print("saved run1.csv and run1_speed_line.png")
