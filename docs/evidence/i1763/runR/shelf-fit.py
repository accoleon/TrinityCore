import json, math, sys, re, numpy as np
W = (205.824, -0.182)
S = json.load(open('coffins.json'))
def frame(v):
    a = np.array([p[:2] for p in v]); ld = a[2] - a[0]; ld /= np.linalg.norm(ld)
    mid = a.mean(0); ln = np.array((ld[1], -ld[0]))
    if ln @ (mid - np.array(W)) < 0: ln = -ln   # outward, away from the well
    return a[0], ld, ln
if sys.argv[1] == 'gen':
    for k, v in S.items():
        o, ld, ln = frame(v)
        for s in range(-4, 24):
            for j in range(-25, 26):
                p = o + s*ld + (j*0.2)*ln
                print(f".bots walkprobe Rayna {p[0]:.2f} {p[1]:.2f} 545")
else:
    vals = [float(re.search(r' vmap=([-0-9.]+) ', l)[1]) for l in open('sect.out')]
    i = 0; out = {}
    for k, v in S.items():
        o, ld, ln = frame(v); P = []
        for s in range(-4, 24):
            row = vals[i:i+51]; i += 51
            for j in range(50):
                if row[j] < 526 <= row[j+1]:
                    P.append(o + s*ld + ((j - 25)*0.2)*ln); break
        P = np.array(P); m = P.mean(0); _, _, vt = np.linalg.svd(P - m); d = vt[0]
        if d @ ld < 0: d = -d
        n = np.array((d[1], -d[0]))
        if n @ ln < 0: n = -n
        res = (P - m) @ n
        # slots: project the mirrored slot positions on the fitted line, then 1.4 yd outward of it
        pts = []
        for x, y, z, _ in v:
            t = (np.array((x, y)) - m) @ d
            q = m + t*d + 1.4*n
            face = (math.atan2(n[1], n[0]) + math.pi) % (2*math.pi)  # o = line direction + 90: faces the well
            pts.append((round(q[0], 2), round(q[1], 2), 528.0, round(face, 4)))
        print(k, 'n', len(P), 'dir', round(math.degrees(math.atan2(d[1], d[0])) % 360, 2), 'resid sd', round(res.std(), 3), 'max', round(abs(res).max(), 2), pts)
        out[k] = pts
    json.dump(out, open('coffins2.json', 'w'))
