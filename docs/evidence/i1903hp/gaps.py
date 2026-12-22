"""gaps.py DB RUNS: rotation casts a minute and the seconds a minute lost in gaps of over 2 s between casts (the part past 1.5 s), per damage dealer and tank,
in the fight's three parts, ours / reference; then what our member logged most inside its gaps."""
import collections, json, sys
from dps_compare import *
OFF = {"Spell Reflection", "Battle Stance", "Defensive Stance", "Avatar", "Charge", "Pummel", "Kick", "Skull Bash", "Tiger's Fury", "Adrenaline Rush", "Purifying Brew", "Celestial Infusion", "Barkskin", "Spear Hand Strike", "Die by the Sword", "Black Ox Brew", "Survival Instincts", "Impending Victory", "Tricks of the Trade", "Keep It Rolling", "Voracious Heart of Ula'tek", "Potion of Recklessness", "Liquid Luster", "Concentrated Silvermoon Health Potion", "Light's Potential", "Incarnation: Avatar of Ashamane", "Harpoon", "Prowl", "Shadowmeld", "Feint"}
if __name__ == "__main__":
    c, pulls = ours(sys.argv[1], [int(r) for r in sys.argv[2].split(",")]); R, RL = reference("26582959"); sp = mpc.Spells()
    for s in ("Brewmaster", "Arms", "Outlaw", "Feral"):
        why = collections.Counter(); T = collections.defaultdict(float); N = collections.Counter(); G = collections.Counter()
        PARTS = ((0, 40), (40, 120), (120, 237))
        def add(side, ts, end):
            for i, (a, b) in enumerate(PARTS):
                b2 = min(b, end)
                if b2 <= a: continue
                x = [t for t in ts if a <= t < b2]; T[side, i] += (b2 - a) / 60; N[side, i] += len(x); G[side, i] += sum(q - p - 1.5 for p, q in zip([a] + x, x + [b2]) if q - p > 2)
        rc = R[s][1]; add("r", [t for i, (t, sid) in enumerate(rc) if sp.name(sid) not in OFF and not (sp.name(sid) in ("Mortal Strike", "Pistol Shot") and any(rc[j][1] == sid and t - rc[j][0] < .7 for j in range(max(0, i - 4), i)))], RL)
        for k, t, m, o, run in pulls:
            g = next(x for x, y in m.items() if y == s); t = min(t, RL); ts = [x for x, i in events(c, run, g, o, o + t * 1e3)[1] if sp.name(i) not in OFF]; add("o", ts, t)
            ev = [((x - o) / 1e3, ty, json.loads(p)) for x, ty, p in c.execute("select t,type,payload from event where run_id=? and guid=? and t between ? and ? and type not in('done','aura','projection','deadly','planned','white','entry','release','claim','cast','taken','cast_verified','pet_white','accepted','landed') order by t", (run, g, o, o + t * 1e3))]
            for p, q in zip(ts, ts[1:]):
                if q - p > 2:
                    L = {f"{ty}:{d.get('what') or d.get('why') or d.get('reason') or d.get('kind') or d.get('state') or ''}:{sp.name(d['spell']) if d.get('spell') else ''}"[:60] for x, ty, d in ev if p < x < q} or {"nothing"}
                    for l in L: why[l] += (q - p - 1.5) / sum(T["o", i] for i in range(3)) if 0 else (q - p - 1.5)
        print(s, " ".join(f"{a}-{b}s: casts {N['o', i] / T['o', i]:.1f}/{N['r', i] / T['r', i]:.1f} lost s {G['o', i] / T['o', i]:.1f}/{G['r', i] / T['r', i]:.1f};" for i, (a, b) in enumerate(PARTS))); M = sum(T["o", i] for i in range(3)); print("   seconds a minute in gaps holding:", {k: round(v / M, 1) for k, v in why.most_common(14)})
