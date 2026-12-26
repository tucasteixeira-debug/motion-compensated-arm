# Run 3 (26 Dec 2026): the C++ Servo class on the real servo, against run 2 (plain C, 21 Dec).
# Reads run3.txt and ../07_direct_drive_run2/run2.txt (lines: level,t_us,pos,load,volt).
# Speed per level = slope of the unwrapped position after the first 200 ms, as in plot_run2.py.
from pathlib import Path
import re
import numpy as np
import matplotlib.pyplot as plt

HERE = Path(__file__).resolve().parent
C2R = 2 * np.pi / 4096                       # counts -> rad


def read_log(path):
    text = path.read_bytes().replace(b"\x00", b"").decode(errors="ignore")
    return np.array([list(map(int, l.split(","))) for l in text.splitlines()
                     if re.match(r"^\s*\d+(,\d+){4}\s*$", l)])


def per_level(D):                            # rows: duty sent, speed, load register, supply
    cut = np.r_[0, np.nonzero(np.diff(D[:, 0]))[0] + 1, len(D)]
    rows = []
    for a, b in zip(cut[:-1], cut[1:]):
        k = D[a:b]
        t = (k[:, 1] - k[0, 1]) / 1e6
        step = (np.diff(k[:, 2].astype(float)) + 2048) % 4096 - 2048    # unwrap at 0/4096
        p = np.r_[0, np.cumsum(step)]
        m = t > 0.2
        rows.append((k[0, 0], abs(np.polyfit(t[m], p[m], 1)[0]) * C2R,
                     np.median(k[5:, 3]), k[m, 4].mean() / 10))
    return np.array(rows)


run2 = per_level(read_log(HERE.parent / "07_direct_drive_run2" / "run2.txt"))[:14]   # going up
run3 = per_level(read_log(HERE / "run3.txt"))
old = {r[0]: r for r in run2}
diff = np.array([100 * (r[1] / old[r[0]][1] - 1) for r in run3])

for r, d in zip(run3, diff):
    print(f"duty {r[0]/10:5.1f} %   run 3 {r[1]:.3f} rad/s   run 2 {old[r[0]][1]:.3f}   "
          f"{d:+.1f} %   load {r[2]:.0f}   supply {r[3]:.1f} V")

OLD, NEW, GREY = "#D9822B", "#1F5FA8", "#6B6B6B"
plt.rcParams.update({"font.size": 11, "axes.labelsize": 11, "axes.titlesize": 11,
                     "axes.titlelocation": "left", "xtick.labelsize": 9, "ytick.labelsize": 9,
                     "legend.fontsize": 10, "legend.frameon": False,
                     "axes.spines.top": False, "axes.spines.right": False})
fig, (a, b, c) = plt.subplots(1, 3, figsize=(10.5, 3.7), layout="constrained")

a.plot(run2[:, 0] / 10, run2[:, 1], "s", ms=8, mfc="none", mew=1.4, color=OLD, label="run 2, plain C")
a.plot(run3[:, 0] / 10, run3[:, 1], "o", ms=4, color=NEW, label="run 3, my C++ class")
a.set(xlabel="duty sent (%)", ylabel="joint speed (rad/s)", xlim=(10, 106), ylim=(0, 5.6))
a.set_title("Same speeds with the class")
a.legend(loc="upper left")

b.axhspan(-2, 2, color="#E9E9E9", lw=0)
b.axhline(0, color=GREY, lw=0.8)
b.plot(run3[:, 0] / 10, diff, "o", ms=5, color=NEW)
b.text(30, -1.75, "grey: within 2 %", color="#505050", fontsize=10)
b.set(xlabel="duty sent (%)", ylabel="run 3 speed minus run 2 (%)", xlim=(10, 106), ylim=(-4, 4))
b.set_title("Only 20 % is off by more than 2 %")

s2, s3 = run2[run2[:, 0] >= 900], run3[run3[:, 0] >= 900]
c.plot(s2[:, 0] / 10, s2[:, 2] / 10, "s", ms=8, mfc="none", mew=1.4, color=OLD, label="run 2, no limit")
c.plot(s3[:, 0] / 10, s3[:, 2] / 10, "o", ms=5, color=NEW, label="run 3, limit 97 %")
c.set(xlabel="duty sent (%)", ylabel="duty the servo received (%)", xlim=(89, 101), ylim=(89, 101))
c.set_title("The class cuts at 97 %")
c.legend(loc="upper left")

fig.savefig(HERE / "run3_vs_run2.png", dpi=200, bbox_inches="tight")
print("saved run3_vs_run2.png")
