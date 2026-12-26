import math
P = [(4166.99, -5071.39), (4162.13, -5090.81), (4161.43, -5116.5), (4167.58, -5133.18), (4194.32, -5151.53)]
def walk_yd(x, y):
    b = 1e9
    for (ax, ay), (bx, by) in zip(P, P[1:]):
        dx, dy = bx - ax, by - ay
        t = max(0, min(1, ((x - ax) * dx + (y - ay) * dy) / (dx * dx + dy * dy)))
        b = min(b, math.hypot(x - ax - t * dx, y - ay - t * dy))
    return b
