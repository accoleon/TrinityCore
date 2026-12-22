#!/usr/bin/env python3
"""policy.py LOG.json OURS.json: one cooldown over the creatures of each stored run, second by second. The rule sees the creatures standing now, their real last hits
and the next wave of three or more (or a boss) with its real time; it shows which second a cooldown would be ordered on, not a damage gained. Worth: n^0.6 summed over
the 20 s after a use. used: what the players or bots did, from the same table."""
import sys, json, bisect, statistics as st
L = json.load(open(sys.argv[1])); O = json.load(open(sys.argv[2])); O = [r for r in O if r['run'][:2] in ('ks', 'ky')]
W = 20
def prep(r):
    life = [v for v in r['life'] if v[2] > 100000]; end = int(r['end']) + 40; a = [0] * (end + W + 2)
    for f, l, d in life:
        for t in range(int(f), min(end, int(l) + 1)): a[t] += 1
    pw = [x ** .6 for x in a]; cum = [0]
    for x in pw: cum.append(cum[-1] + x)
    val = lambda t: cum[min(len(cum) - 1, t + W)] - cum[min(len(cum) - 1, t)]
    # the stand of a wave: its last first hit
    nxt = [(int(w[2]), w[1] >= 3 or w[3]) for w in r['waves']]; nxt = [t for t, k in nxt if k]
    known = [[], []]
    return dict(a=a, val=val, stands=nxt, end=end, life=life)
def nowworth(p, t):
    """The creatures standing at t alone, to their last hits."""
    ls = [v[1] for v in p['life'] if int(v[0]) <= t <= v[1] + 1]
    return sum(sum(1 for x in ls if x > t + k) ** .6 for k in range(W))
def sim(p, cd, rule):
    t = 0; uses = []; ready = 0
    while t < p['end']:
        if t >= ready and p['a'][t]:
            i = bisect.bisect_right(p['stands'], t); s = p['stands'][i] if i < len(p['stands']) else None
            if s is None or not rule(p, t, s, cd):
                uses.append((t, p['val'](t))); ready = t + cd
        t += 1
    return uses
never = lambda p, t, s, cd: False
def old(pace):
    # the rule before: the next stand at the fight's end and the pace's share of 26 s, and its two clauses
    def f(p, t, s, cd):
        now = [v[1] - t for v in p['life'] if int(v[0]) <= t <= v[1] + 1]; sec = max(now, default=0); n = len(now); inn = sec + 26 * pace; nn = p['a'][s]
        nw = min(sec, 20) * n ** .6; nx = 20 * nn ** .6
        return (sec <= 10 and inn < 60 and nw < nx * (1 - inn / 60)) or (nn >= 5 and inn <= 30 and nn >= 2 * n)
    return f
def new(margin, most):
    def f(p, t, s, cd):
        d = s - t
        return d <= most and d < cd and p['val'](s) * (1 - d / cd) > margin * nowworth(p, t)
    return f
def score(rs, cd, rule): 
    u = [sim(p, cd, rule) for p in rs]; n = sum(map(len, u)); return n, sum(x[1] for v in u for x in v)
if __name__ == '__main__':
    for name, rs in (('log 26968381', L[:1]), ('other logs', L[1:]), ('ours +24', [r for r in O if r['level'] == 24]), ('ours +20', [r for r in O if r['level'] == 20])):
        ps = [prep(r) for r in rs]
        for cd in (30, 60, 90, 120):
            base = score(ps, cd, never); row = [f'cast when ready {base[0]} uses, worth {base[1]:.0f}']
            for lab, rule in (('before, pace 1', old(1)), ('before, pace 3', old(3)), *((f'm{m} max{x}', new(m, x)) for m, x in ((1, 30), (1.25, 30), (1.25, 45), (1.5, 45)))):
                s = score(ps, cd, rule); row.append(f'{lab}: {s[0] - base[0]:+d} uses {100 * (s[1] / base[1] - 1):+.1f}%')
            print(name, f'cooldown {cd} s |', ' | '.join(row))
