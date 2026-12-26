# Run 2 (21 Dec 2026): direct drive, speed against real voltage, 24 levels.
# Reads run2.txt (the monitor log), keeps the data lines level,t_us,pos,load,volt,
# speed per level = slope of unwrapped position after the first 200 ms,
# voltage = duty x register 62 (0.1 V units). Line fitted through 20-80 % going up.
from pathlib import Path
import re
import numpy as np
import matplotlib.pyplot as plt

HERE = Path(__file__).parent
C2R = 2 * np.pi / 4096

raw = (HERE / "run2.txt").read_bytes().replace(b"\x00", b"").decode(errors="ignore")
rows = [list(map(int, l.strip().split(","))) for l in raw.splitlines()
        if re.match(r"^\s*-?\d+(,-?\d+){4}\s*$", l)]
D = np.array(rows)
lev = D[:, 0]
br = np.r_[0, np.nonzero(np.diff(lev))[0] + 1, len(lev)]

res = []
for a, b in zip(br[:-1], br[1:]):
    blk = D[a:b]
    t = (blk[:, 1] - blk[0, 1]) / 1e6
    p = blk[:, 2].astype(float)
    st = np.diff(p); st[st > 2048] -= 4096; st[st < -2048] += 4096
    pu = np.r_[p[0], p[0] + np.cumsum(st)]
    m = t > 0.2
    slope = np.polyfit(t[m], pu[m], 1)[0]
    V = blk[0, 0] / 1000 * blk[:, 4].mean() / 10
    res.append((blk[0, 0], V, abs(slope) * C2R))
R = np.array(res)
up, dn = R[:14], R[14:]          # 20..100 % going up, then 98..80 % coming down
k, c0 = np.polyfit(up[:4, 1], up[:4, 2], 1)
Ke, V0 = 1 / k, -c0 / k
for r in R:
    line = (r[1] - V0) / Ke
    print(f"duty {r[0]/10:5.1f} %  V={r[1]:6.3f}  w={r[2]:6.3f} rad/s  vs line {100*(r[2]-line)/line:+.1f} %")
print(f"Ke = {Ke:.3f} V.s/rad   V0 = {V0:.3f} V")

UPC, DNC, GREY = "#1f5fa8", "#d9822b", "#6B6B6B"
plt.rcParams.update({"font.size": 9, "axes.spines.top": False, "axes.spines.right": False})
fig, axs = plt.subplots(1, 3, figsize=(7.2, 2.7), gridspec_kw=dict(wspace=0.45))

a = axs[0]
a.plot(D[:, 1] / 1e6, D[:, 4] / 10, ".", ms=1, color="#9a9a9a", alpha=0.4)
mid = np.array([(D[x:y, 1].mean() / 1e6, D[x:y, 4].mean() / 10) for x, y in zip(br[:-1], br[1:])])
a.plot(mid[:, 0], mid[:, 1], "o-", ms=3, color="k", lw=0.8)
a.set_ylim(11.5, 12.8); a.set_xlabel("time [s]"); a.set_ylabel("supply, register 62 [V]")
a.set_title("Supply stays at 12.3 V", loc="left")

b = axs[1]
v = np.linspace(0, 12.6, 50)
b.plot(v, np.clip((v - V0) / Ke, 0, None), "-", color=GREY, lw=0.9)
b.plot(up[:, 1], up[:, 2], "o", ms=4, color=UPC, label="going up")
b.plot(dn[:, 1], dn[:, 2], "s", ms=3.5, mfc="none", color=DNC, label="coming down")
b.set_xlabel("applied voltage = duty × reg. 62 [V]"); b.set_ylabel("joint speed [rad/s]")
b.set_title("Straight line, then flat", loc="left")
b.text(1.0, 4.3, f"line through 20–80 %:\nK_e = {Ke:.2f} V·s/rad\nV₀ = {V0:.2f} V", fontsize=7, color=GREY)
b.legend(loc="lower right", fontsize=7, frameon=False)

c = axs[2]
dev = lambda s: 100 * (s[:, 2] - (s[:, 1] - V0) / Ke) / ((s[:, 1] - V0) / Ke)
c.axhline(0, color=GREY, lw=0.8)
c.plot(up[:, 0] / 10, dev(up), "o-", ms=4, lw=0.8, color=UPC)
c.plot(dn[:, 0] / 10, dev(dn), "s-", ms=3.5, mfc="none", lw=0.8, color=DNC)
c.set_xlabel("duty [%]"); c.set_ylabel("speed vs line [%]")
c.set_title("Knee between 96 and 98 %", loc="left")
c.set_xlim(15, 103); c.set_ylim(-2, 3)

fig.savefig(HERE / "run2_speed_voltage.png", dpi=400, bbox_inches="tight")
print("saved run2_speed_voltage.png")
