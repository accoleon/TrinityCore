"""replay.py: this branch's rule asked at every recorded second (state.py, beside.py; one creature's spike): the first second of each fight at which the next route pull is brought, the recorded second at which any
new route creature fought next, and the deaths in the 30 s after the ask. saved: that second less (ask + walk at 8 yd/s); the longer fight of two packs together is not taken off (sim.py does).
merged: the same with the merged conditions (95% mana, no forced fight, 80% healer health, no bound on creatures)."""
import collections, sys, beside as B, state as S
from castlib import P
MANA, FORCED, HH = "healer's mana under 95%", "forced fight", "healer's health under 80%"
def ask(q, t, new, cap=11, drop=()):
    F, r = q.state(t)
    if not [u for u in F if q.cr[u]["entry"] not in S.SUMMONS]: return None
    bars = [k for k in r if not (new and k in (MANA, FORCED, HH)) and k not in drop]
    if bars: return bars[0], None
    a, d = B.ask(q, t)
    if a != "fits": return a, None
    n, pack, yd, k, kill = d; C = 1.1 ** (q.p["level"] - 24); load = sum(min(1, q.health(u, t, P.HP[q.cr[u]["entry"]] * C) / (P.HP[q.cr[u]["entry"]] * C)) for u in F if q.cr[u]["entry"] in P.HP and q.cr[u]["entry"] not in S.SUMMONS)
    if new and q.mana(t) < .25 + .0035 * kill: return "the healer's mana for the fight", None
    if new and load + pack > cap: return "more than 11 creatures", None
    return "opens", (n, pack, yd, k, kill, load)
VAR = [('merged', False, ()), ('this branch', True, ())] + [('  and without: ' + k, True, (k,)) for k in ('an Effigy lives', 'a creature off the tank', 'a member under 60%', 'fought under 5 s')]
def run(parties, lvl, show=False):
    for name, new, drop in VAR:
        o = []; why = collections.Counter(); ln = []; np = sum(q.p["level"] == lvl for q in parties.values())
        for n, q in parties.items():
            if q.p["level"] != lvl: continue
            until = -1; done = set()
            for t in range(18, int(q.end)):
                x = ask(q, t, new, drop=drop)
                if not x: continue
                if t < until: continue
                why[x[0]] += 1
                if x[1] and x[1][0] not in done:
                    num, pack, yd, k, kill, load = x[1]; start = min([c["a"] for c in q.cr.values() if c["spawn"] in S.OF and c["a"] > t + 1] or [None], key=lambda v: v or 1e9)
                    if start is None: continue
                    done.add(num); s = max(0, start - t - yd / 8); d = sum(t < x <= t + 30 for x, *_ in q.p["deaths"]); o.append((s, d, load + pack)); until = start
                    ln.append(f"{n} {t} s: route pull {num} ({pack}, {yd} yd) to {k} creatures ({load:.1f} of health), mana {100 * q.mana(t):.0f}%, projected {kill:.0f} s; recorded at {start:.0f}, saved {s:.0f}, deaths in 30 s {d}")
        print(f"+{lvl} {name}: {len(o)} overlaps in {np} parties, {sum(x[0] for x in o) / np:.0f} s saved a party, members dying within 30 s of an ask {sum(x[1] for x in o)}; most creatures {max([x[2] for x in o] or [0]):.1f}; refusals, s:", dict(why.most_common(9)))
        if show and name == 'this branch': print("\n".join("   " + x for x in ln))
if __name__ == "__main__":
    if len(sys.argv) > 1: run(S.parties(sys.argv[1]), int(sys.argv[2]))
    else:
        for l in (20, 24): run(B.PARTIES, l, True)
