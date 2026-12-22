#!/usr/bin/env python3
"""deaths.py: every first death of a stand (all others alive) before The Hoardmonger: the last 3 s of hits, health, defensives, group cooldowns, healer casts, creatures, casts that finished."""
import lib, collections, sys
nm = lambda p: lib.SP.get(p["spell"], str(p["spell"])) if p["spell"] else "melee"
n = 0
for s in lib.PARTIES:
    P = lib.Party(s); F = P.firsts(); al = [d for d in P.deaths if d[0] < P.hoard]
    print(f"\n######## {s}: {len(al)} deaths, {len(F)} with the other four alive")
    for t, g, p, x, y in F:
        n += 1; r = P.role[g]; mx = P.hp[g][0][3]; nxt = [f"{P.role[a]} +{b-t:.1f}" for b, a, *_ in al if 0 < b - t < 20]
        H = [(a, q, lx, ly) for a, q, lx, ly in P.taken[g] if t - 3 <= a <= t + .05]; mx = max([q["max_hp"] for _, q, *_ in H] or [1])
        print(f"\n[{n}] {s} {t:.1f} s {r}, killed by {p.get('killer_name')} at ({x:.0f},{y:.0f}); then {', '.join(nxt) or 'nobody'}")
        print("  health before, s: " + " ".join(f"-{b}:{P.health(g, t-b):.0%}" for b in (10, 8, 6, 5, 4, 3, 2, 1.5, 1, .5, .2)))
        for a, q, *_ in H:
            if q["damage"] or q["absorbed"]: print(f"   {a-t:+.2f} {nm(q):16s} {q['source'][:22]:22s} raw {q['original']/1e3:.0f}k took {q['damage']/1e3:.0f}k absorbed {q['absorbed']/1e3:.0f}k staggered {(q.get('staggered') or 0)/1e3:.0f}k hp {q['hp']/mx:.0%}")
        big = collections.Counter()
        for a, q, *_ in P.taken[g]:
            if t - 6 <= a <= t + .05: big[nm(q)] += q["damage"] / mx
        print("  last 6 s, share of max health: " + ", ".join(f"{k} {v:.0%}" for k, v in big.most_common(6)) + f"; healed {sum(q['effective'] for a, _, q in P.heals[g] if t-6 <= a <= t)/mx:.0%}, by the healer {sum(q['effective'] for a, h, q in P.heals[g] if t-6 <= a <= t and P.role.get(h)=='Resto' )/mx:.0%}")
        def st(who, table):
            o = []
            for sp, v in table.items():
                u = P.used(who, sp, t); cd = v[1]; o.append(f"{v[0]} " + ("never used" if u is None else f"{t-u:.0f}s ago") + (" READY" if u is None or t - u >= cd else ""))
            return ", ".join(o)
        pt = [a for a, k in P.pots[g] if k == lib.POT and a <= t]
        print("  own: " + st(g, lib.OWN[r]) + f"; health potion {'%.0fs ago' % (t-max(pt)) if pt else 'never used READY'}")
        print("  group: " + "; ".join(f"{v[0]} " + ("never" if (u := P.used(P.gid[v[2]], sp, t)) is None else f"{t-u:.0f}s ago") + (" READY" if u is None or t - u >= v[1] else "") for sp, v in lib.GROUP.items()))
        hg = P.gid["Resto"]; print("  healer: " + " ".join(f"{a-t:+.1f}:{lib_name(sp) if False else sp}>{(tg or '')[:4]}" for a, sp, tg in P.casts[hg] if t - 6 <= a <= t))
        print("  others: " + " ".join(f"{P.role[o]} {P.health(o, t):.0%}" for o in P.role if o != g))
        M = P.mobs(t); vic = collections.Counter()
        for a, q in M: vic[q[4]] += 1
        print(f"  creatures {len(M)}: " + ", ".join(f"{v} {k}" for k, v in vic.most_common()))
        act = {q["source_guid"]: 1 for a, q, *_ in P.taken[g] if t - 4 <= a <= t and q["source_guid"].startswith("Crea") and not q["spell"]}
        fin = [(a, q["caster_entry"], q["spell"]) for a, gg, k, _, _, q in P.ev if t - 8 <= a <= t and k == "timeline/enemy_cast" and q["spell"] in (1241214, 1297696)]
        un = [q["why"] for a, gg, k, _, _, q in P.ev if t - 8 <= a <= t and k == "controller/kick_unassigned"]
        print(f"  swinging at it: {len(act)}; Earth Bolt/Healing Breeze casts ended in 8 s: {[(round(a-t,1), sp) for a,_,sp in fin]}; not assigned: {un[:3]}")
        for a, gg, k, _, _, q in P.ev:
            if t - 5 <= a <= t + 3 and k in ("controller/defensive_hit", "timeline/defensive", "timeline/deadly") and (q.get("member", "")[:4] or P.role.get(gg)) and (lib.ROLE.get((q.get("member") or "")[:4]) == r or gg == g):
                if k != "timeline/deadly": print(f"   {a-t:+.1f} {k} " + str({z: q.get(z) for z in ("driver_spell", "drivers", "spell_name", "projected_pct", "projection_pct", "covered", "no_defensive", "order_state", "order_reason", "predicted_for_ms") if q.get(z) not in (None, "")}))
