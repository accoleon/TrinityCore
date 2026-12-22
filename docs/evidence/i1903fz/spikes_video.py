"""The Bonespikes of the first Bonespike Slam of 26582959 as the Outlaw's video shows them (file time 345.14 s): the base of each spike in pixels, put on the floor with the
three piles and the healer as known points (their world positions from the spawns and the log).  Prints each spike in the slam's frame.  usage: uv run --with numpy spikes_video.py"""
import math, numpy as np
KNOWN = [((1160, 158), (4267.3, -5214.06)), ((62, 418), (4212.34, -5235.69)), ((1545, 975), (4266.37, -5266.61)), ((870, 622), (4248.6, -5250.4))]
CHECK = [((948, 498), (4251.4, -5245.2), "boss, the middle of its ring")]
SPIKES = [(822,137),(918,158),(960,118),(1051,130),(802,175),(822,224),(908,215),(996,188),(1004,230),(1020,230),(1078,197),(1083,270),(1168,278),(1160,218),(1208,243),(1248,183),(1288,212),(1380,187),(1380,265),(1520,238),
          (1316,310),(1228,344),(1245,398),(1116,393),(1100,445),(1335,417),(1364,350),(1492,330),(1638,300),(1548,408),(1480,437),(893,308),(1022,312),(1056,332),(1030,400),(1008,400),(930,260)]
SLAM = (4246.46, -5240.93); LOGFACING = 2.32            # the angle in log coordinates (x_log = -y, y_log = x)
A, b = [], []
for (u, v), (x, y) in KNOWN:
    x -= SLAM[0]; y -= SLAM[1]; A += [[u, v, 1, 0, 0, 0, -u * x, -v * x], [0, 0, 0, u, v, 1, -u * y, -v * y]]; b += [x, y]
h = np.append(np.linalg.solve(np.array(A, float), np.array(b, float)), 1).reshape(3, 3)
def world(p): q = h @ np.array([*p, 1.]); return q[:2] / q[2]
for p, w, n in CHECK: print(n, "off by", np.round(world(p) - (np.array(w) - SLAM), 1))
rows = []
for p in SPIKES:
    x, y = world(p); lx, ly = -y, x; th = (math.atan2(ly, lx) - LOGFACING + math.pi) % (2 * math.pi) - math.pi; rows.append((math.hypot(x, y), th, x, y))
rows.sort(); P = np.array([r[2:] for r in rows]); D = np.hypot(*(P[:, None] - P[None]).transpose(2, 0, 1)) + np.eye(len(P)) * 99
for (r, t, *_), d in zip(rows, D.min(1)): print(f"{r:5.1f} yd {math.degrees(t):6.0f} deg, nearest other {d:4.1f}")
r = np.array([q[0] for q in rows]); t = np.degrees([q[1] for q in rows]); print(len(rows), "spikes; angle", t.min().round(), t.max().round(), "distance", r.min().round(1), r.max().round(1), "nearest other median", np.median(D.min(1)).round(1))
print("in bands of 6 yd", np.histogram(r, np.arange(0, 60, 6))[0], "a square yard", (np.histogram(r, np.arange(0, 60, 6))[0] / (math.pi / 3 * np.diff(np.arange(0, 60, 6) ** 2))).round(3))
w1 = world((1208 - 19, 243)); w2 = world((1208 + 19, 243)); w3 = world((1335 - 25, 412)); w4 = world((1335 + 25, 412)); print("a spike's disc is", np.hypot(*(w1 - w2)).round(1), "and", np.hypot(*(w3 - w4)).round(1), "yd wide")
