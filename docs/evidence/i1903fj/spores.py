"""Toxic Spores 1234846 as the spell data has it: 12 s, one tick at the touch and one each 2 s after the first touch, a tick deals the aura's stacks
times 148k (unmitigated, +24), a new touch adds a stack and renews the 12 s, a dispel takes every stack.  One draw a replay of who touches each
mushroom and of when each bearer is dispelled."""
import numpy as np
# who touches: chance by (Resto, Feral, Arms, Outlaw); the tank takes what is left when it is within 12 yd
CAP = 2; CAP_TANK = 7      # a bearer takes the next mushroom while it carries at most this many stacks
SHARE4 = np.array([.15, .34, .23, .27])

def wave(rng, start, count, soak, cure, ready):
    """[(t, member 0-3 or 4 the tank, stacks)] of one channel. `ready`: [Detox, Remove Corruption, Poison Cleansing Totem] ready times, kept."""
    land = sorted(start + 1.1 * (k // (count // 6) + 1) + 1.0 + rng.gamma(4, .35) for k in range(count))
    stack, first, last, gone, out = {}, {}, {}, {}, []; alive = list(range(4)); touch = {}
    for t in land:
        near = rng.random() < .58; low = min(stack.get(m, 0) if last.get(m, -99) + 12 > t else 0 for m in alive)
        have = lambda m: stack.get(m, 0)
        if soak == "none": who = int(rng.choice(4, p=SHARE4 / SHARE4.sum()))
        elif soak == "ref": who = 4 if rng.random() < .62 else 0
        elif near and have(4) <= (low + 1 if soak == "current" else CAP_TANK): who = 4
        elif soak in ("current", "tank"): who = int(rng.choice([m for m in alive if have(m) == low]))
        else:                                                                   # bearers first, up to CAP + 1 stacks, else the clean member
            b = [m for m in alive if 0 < have(m) <= CAP]; who = b[0] if b else int(rng.choice([m for m in alive if have(m) == low], p=None))
        touch.setdefault(who, []).append(t); stack[who] = stack.get(who, 0) + 1; last[who] = t
    # the board, every 0.1 s
    st, tick, end = {}, {}, {}; events = sorted((t, m) for m, v in touch.items() for t in v); i = 0; pct = None; t = start; stop = land[-1]
    while t < start + 28:
        while i < len(events) and events[i][0] <= t:
            _, m = events[i]; i += 1
            if m not in st: st[m] = 0; tick[m] = t; seen = t
            st[m] += 1; end[m] = t + 12
        for m in list(st):
            while m in st and tick[m] <= t: out.append((tick[m], m, st[m])); tick[m] += 2
            if t >= end[m]: del st[m]
        if pct and st and t >= pct[0]:
            m = max(st, key=st.get) if cure != "current" else min(st, key=lambda q: tick[q]); del st[m]; pct = (pct[0] + 1.5, pct[1])
            if pct[0] > pct[1]: pct = None
        order = sorted(st, key=lambda m: -st[m]) if cure in ("stacks", "settled") else sorted(st, key=lambda m: end[m] + (100 if m == 4 and cure == "tank_last" else 0))
        more = i < len(events)
        if len(st) >= 2 and ready[2] <= t and (cure == "current" or not more or i >= len(events) - 1): ready[2] = t + 120; pct = (t + 1.5, t + 6)
        for m in order:
            free = [d for d in (0, 1) if ready[d] <= t]
            if not free or m not in st: continue
            # settled: while mushrooms are still out a cure is spent only when both stand ready and another is back before the last one is touched
            if cure == "settled" and more and not (st[m] >= 3 and len(free) == 2): continue
            if rng.random() < .15: ready[free[0]] = t + 8; del st[m]            # answered 0.2 to 0.8 s after the need
        t += .1
    return out

def touches(rng, n, supplies, two, soak, cure):
    """[(t, member, stacks by replay)] for the four members other than the tank."""
    grid = {}
    for r in range(n):
        ready = [0, 0, 0]
        for a in supplies:
            for t, m, k in wave(rng, a, 12 if a > two else 6, soak, cure, ready):
                if m < 4: grid.setdefault((round(t, 1), m), np.zeros(n))[r] += k
    return [(t, m, v) for (t, m), v in sorted(grid.items())]

if __name__ == "__main__":
    import sys
    for soak, cure, cap, tank in (("none", "current", 0, 0), ("current", "current", 0, 0), ("tank", "current", 0, 7), ("current", "stacks", 0, 0), ("bearer", "current", 1, 2), ("bearer", "current", 2, 3), ("bearer", "current", 2, 2),
                                  ("bearer", "current", 3, 3), ("bearer", "stacks", 2, 3), ("bearer", "settled", 2, 3), ("ref", "settled", 9, 9)):
        CAP, CAP_TANK = cap, tank; rng = np.random.default_rng(5); s = dict(all=0., tank=0., one=[], rate=0); N = 400
        for r in range(N):
            ready = [0, 0, 0]
            for a in (30.25, 70.35, 110.45, 150.55, 190.65, 230.75):
                w = wave(rng, a, 12 if a > 143 else 6, soak, cure, ready); s["all"] += sum(k for *_, k in w); s["tank"] += sum(k for _, m, k in w if m == 4)
                s["one"].append(max([sum(k for _, m, k in w if m == q) for q in range(4)])); s["rate"] = max([s["rate"]] + [k for _, m, k in w if m < 4])
        print(f"soak {soak:8} cure {cure:8} caps {cap} {tank}: stack-ticks a fight: party {s['all'] / N:.0f}, tank {s['tank'] / N:.0f}, the four others {(s['all'] - s['tank']) / N:.0f}; a wave's worst member median {np.median(s['one']):.0f}, 90th percentile {np.percentile(s['one'], 90):.0f}, most stacks {s['rate']}")
