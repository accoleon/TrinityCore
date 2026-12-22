"""stand_ground.py: which spots round a gather's stand the server's choice asks, what refuses each, and which ground is out of the patrol's way, from the server's own sight and navmesh data (ground.cpp, run in the slice's builder)."""
import subprocess, math, collections as C
P504 = [(4316.55, -5015.4, 98.2), (4308.75, -5053.17, 98.5), (4300.12, -5078, 98.5), (4300.33, -5094.36, 98.4), (4296.27, -5114.47, 98.5), (4299.5, -5130.6, 98.9)]
P565 = [(4194.32, -5151.53, 98.3), (4167.58, -5133.18, 97.4), (4161.43, -5116.5, 95.8), (4162.13, -5090.81, 93.3), (4166.99, -5071.39, 90.2)]
SPAWN = {'5': [(4311, -5120), (4315, -5121), (4315, -5114), (4320, -5115), (4315, -5117)], '4': [(4259, -5051), (4257, -5048), (4262, -5053)], '6': [(4290, -5045)], '8': [(4299, -5045)], '9': [(4280, -5091)], '518': [(4254, -5073)],
         '12': [(4146, -5072), (4140, -5080), (4144, -5072), (4138, -5070)], '625': [(4120, -5124), (4126, -5127), (4125, -5121)], '593': [(4249, -5166)], 'route pull 13+': [(4216, -5145), (4219, -5145), (4217, -5141), (4214, -5146)]}
REACH, STILL = 33.0, 28.5       # BotPatrolRules::StandReach at an aggro reach of 18.5 yd; ClearOfUnengaged: 15.5 + 5 + the party's spread
def ask(q):
    r = subprocess.run(['docker', 'exec', '-i', 'wow-i1903hc-builder', '/build/hc/ground', '/build/hc/data', '2825'], input='\n'.join(q) + '\n', capture_output=True, text=True).stdout.split(); return [float(x) for x in r]
def fine(p, step=5.0):
    o = []
    for a, b in zip(p, p[1:]):
        n = max(1, int(math.dist(a, b) / step)); o += [tuple(a[i] + (b[i] - a[i]) * k / n for i in range(3)) for k in range(n)]
    return o + [p[-1]]
d2 = lambda a, b: math.hypot(a[0] - b[0], a[1] - b[1])
def look(name, place, path, left, ring_max, wide):
    F = fine(path); print(f'== {name}: stand ({place[0]:.0f},{place[1]:.0f}), {min(d2(place, f) for f in F):.0f} yd from the path; unpulled: {", ".join(left)}')
    spots = [(r, place[0] + r * math.cos(2 * math.pi * b / 12), place[1] + r * math.sin(2 * math.pi * b / 12)) for r in range(5, ring_max + 1, 5) for b in range(12)]
    z = ask([f'h {x} {y} {place[2]}' for _, x, y in spots]); see = ask([f's {place[0]} {place[1]} {place[2]} {x} {y} {h}' for (_, x, y), h in zip(spots, z)]); walk = ask([f'w {place[0]} {place[1]} {place[2]} {x} {y} {h}' for (_, x, y), h in zip(spots, z)])
    T = C.Counter(); T2 = C.Counter(); hid = []
    for (r, x, y), h, s, w in zip(spots, z, see, walk):
        if h < -900 or abs(h - place[2]) > 4: T['no ground or another height'] += 1; T2['no ground or another height'] += 1; continue
        if not s: T['not in sight of the stand'] += 1; T2['not in sight of the stand'] += 1; continue
        near = [f for f in F if d2(f, (x, y)) <= REACH]; seen = near and any(ask([f's {f[0]} {f[1]} {f[2]} {x} {y} {h}' for f in near]))
        still = [k for k in left if any(d2(c, (x, y)) < STILL for c in SPAWN[k])]
        why = 'patrol reaches it' if seen else 'an unpulled pack' if still else 'no way' if w < 0 else 'free'
        T[why] += 1; T2['patrol comes within reach, sight not asked' if near else 'an unpulled pack' if still else 'no way' if w < 0 else 'free'] += 1
        if near and not seen: hid.append((r, round(x), round(y), round(min(d2(f, (x, y)) for f in F)), still, round(w)))
    print('   spots asked up to %d yd:' % ring_max, dict(T)); print('   the same without the sight test:', dict(T2)); print('   (ring, x, y, yd from the path, unpulled packs near, yd walked) within reach but hidden:', hid[:14])
    G = [(x, y) for x in range(int(place[0]) - wide, int(place[0]) + wide + 1, 5) for y in range(int(place[1]) - wide, int(place[1]) + wide + 1, 5)]
    G = [g for g in G if min(d2(f, g) for f in F) > REACH and not any(d2(c, g) < STILL for k in left for c in SPAWN[k])]
    z = ask([f'h {x} {y} {place[2]}' for x, y in G]); G = [(x, y, h) for (x, y), h in zip(G, z) if h > -900]; w = ask([f'w {place[0]} {place[1]} {place[2]} {x} {y} {h}' for x, y, h in G]); s = ask([f's {place[0]} {place[1]} {place[2]} {x} {y} {h}' for x, y, h in G])
    ok = sorted((q, x, y, round(h), bool(v), round(min(d2(f, (x, y)) for f in F))) for (x, y, h), q, v in zip(G, w, s) if q >= 0)
    print(f'   ground out of its reach within {wide} yd that can be walked to: {len(ok)} points of a 5 yd grid; nearest (yd walked, x, y, z, in sight of the stand, yd from the path):', ok[:12])
look('first gather, bound 8 (route pulls 1 2 3 8.1)', (4313, -5033, 99.2), P504, ['4', '5', '6', '8', '9'], 25, 90)
look("the projection's place, the guide's stand (route pulls 1 2 3 4 8.1)", (4303, -5033, 100.3), P504, ['5', '6', '8', '9'], 25, 90)
look('first gather, bound 11 (route pulls 1 2 3 4 8.1)', (4313, -5033, 99.2), P504, ['5', '6', '8', '9'], 25, 90)
look('the references of +5 to +20 (route pulls 1-6 and 8)', (4320, -5168, 101.6), P504, ['593'], 25, 40)
look("route pulls 10 and 11's first pack", (4165, -5153, 98.5), P565, ['12', '625', 'route pull 13+'], 40, 70)
