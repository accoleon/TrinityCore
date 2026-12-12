# Profaned Sarcophagi (261542) on the candle ledge round the Soulcoil Well: rows on the free stretches of the ledge's
# flat 532.7 floor (candle-ledge-ring-vmap.txt, r 77), mirrored across the arena's axis; z from the nearest probe.
import math
W = (205.824, -0.182379); R = 77.0; L = 6.1; GAP = 1.6
ring = {}
for l in open(__file__.rsplit('/', 1)[0] + '/candle-ledge-ring-vmap.txt'):
    d, r, x, y, z = l.split()
    if float(r) == R: ring[int(d)] = float(z)
north = [(56.0, 86.0, 4), (92.0, 122.0, 4), (137.0, 147.0, 1)]
segs = north + [(360 - b, 360 - a, n) for a, b, n in north]
pts = []
for a, b, n in segs:
    mid = (a + b) / 2; pitch = math.degrees((L + GAP) / R)
    for i in range(n):
        d = mid + (i - (n - 1) / 2) * pitch
        x = W[0] + R * math.cos(math.radians(d)); y = W[1] + R * math.sin(math.radians(d))
        o = math.atan2(W[1] - y, W[0] - x) % (2 * math.pi)
        z = ring[min(ring, key=lambda k: abs(k - d))]
        z = 532.69 if abs(z - 532.69) < 0.5 else z  # the ledge floor; a trim 0.4 yd lower is not where a coffin rests
        pts.append((d, x, y, z, o))
pts.sort()
for i, (d, x, y, z, o) in enumerate(pts):
    print(f"(99830001+{i},261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,{x:.2f},{y:.2f},{z:.2f},{o:.4f},604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0){',' if i < len(pts) - 1 else ';'}  -- {d:.1f} deg")
