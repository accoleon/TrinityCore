"""How often the patrol 11000565 meets the walks across its path, without and with BotPatrolRules::WalkDelay (a copy), over every second of its lap.

usage: python3 patrol_pass.py
Path 24585501 (world.waypoint_path_node) walked at 2.5 yd/s; party 8.1 yd/s, last member 12 yd behind; aggro reach 18.5 yd, the rule keeps 3 more.
The straight ways are the ones on which i1903dd run 5's parties woke it. Last lines: the fight at route pull 11's eastern creatures (11000608 ...),
members up to 8 yd round them, for a pull begun at any second, at once and with the wait of PatrolGate (need 15 s + 5 s a creature, bound 30 s)."""
import math, statistics as st
N = [(4161, -5116), (4168, -5133), (4194, -5152), (4168, -5133), (4161, -5116), (4162, -5091), (4167, -5071), (4162, -5091)]
V, W, TAIL, REACH = 2.5, 8.1, 12, 18.5
S = [math.dist(N[i], N[(i + 1) % 8]) / V for i in range(8)]; LAP = sum(S)
def at(t):
    t %= LAP
    for i, s in enumerate(S):
        if t < s: a, b = N[i], N[(i + 1) % 8]; return a[0] + t / s * (b[0] - a[0]), a[1] + t / s * (b[1] - a[1])
        t -= s
    return N[0]
def meets(a, b, t0, delay, reach):
    L = math.dist(a, b); end = delay + (L + TAIL) / W; t = 0
    while t <= end:
        p = at(t0 + t)
        for back in (0, TAIL / 2, TAIL):
            y = min(max((t - delay) * W - back, 0), L) / L
            if math.dist((a[0] + y * (b[0] - a[0]), a[1] + y * (b[1] - a[1])), p) <= reach: return True
        t += .5
    return False
WAYS = {'route pull 12 to Salmon Pool 11000458': ((4140, -5080), (4219, -5088)), 'Barrel 11000492 to Salmon Pool 11000458': ((4124, -5115), (4219, -5088)),
        'Barrel 11000492 to Barrel 11000453': ((4124, -5115), (4309, -5179)), 'route pull 10 to route pull 11': ((4195, -5063), (4123, -5124)),
        'route pull 12 to Barrel 11000469': ((4142, -5072), (4116, -5127))}
print(f'lap {LAP:.0f} s')
T = range(int(LAP))
for n, (a, b) in WAYS.items():
    old = [meets(a, b, t, 0, REACH) for t in T]; new = []; wait = []
    for t in T:
        d = next((d for d in range(21) if not meets(a, b, t, d, REACH + 3)), None); wait.append(d or 0); new.append(meets(a, b, t, d or 0, REACH))
    print(f'{n:42s} met {100 * st.mean(old):3.0f}% of starts, with the rule {100 * st.mean(new):3.0f}%; mean wait {st.mean(wait):.1f} s, longest {max(wait)} s')
P = (4163, -5155); near = [math.dist(at(t), P) - 8 <= REACH for t in range(2 * int(LAP) + 60)]
def joined(t, f): return any(near[(t + k) % int(LAP)] for k in range(f))
def back(t): return next((k for k in range(int(LAP)) if near[(t + k) % int(LAP)]), 999)
for f in (30, 45, 60):
    new = []; wait = []
    for t in T:
        need = 40; w = 0; turned = near[t]
        while w < 30 and not (not near[(t + w) % int(LAP)] and (back(t + w) >= need or turned or back(t + w) >= need / 2)): turned = turned or near[(t + w) % int(LAP)]; w += 1
        wait.append(w); new.append(joined(t + w, f))
    print(f'fight of {f} s at route pull 11 east: joined {100 * st.mean(joined(t, f) for t in T):3.0f}% of starts, with the wait {100 * st.mean(new):3.0f}%; mean wait {st.mean(wait):.1f} s')
