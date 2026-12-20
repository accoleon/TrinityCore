#!/usr/bin/env python3
"""Our tank over the first gather's stand (chain 12 'stand' row) in the same terms as ref_stand_sustain.py: damage taken per
source creature (swings, landed, avoided, damage before mitigation, health removed) per second over SPAN s (or to the
tank's death), distinct melee attackers per 5 s, healing received per spell (effective) and absorbs per aura.
Usage: stand_sustain.py DB RUN SPAN SUFFIX..."""
import collections, json, sqlite3, sys
db, run, span = sys.argv[1], int(sys.argv[2]), float(sys.argv[3])
con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
J = lambda p: json.loads(p) if p and p.startswith("{") else {}
NAMES = ["Viadok", "Kukokarn", "Tuflashor", "Tretrarreis", "Saedragliax"]
pool = collections.defaultdict(float)
for suf in sys.argv[4:]:
    party = [n[:12 - len(suf)] + suf for n in NAMES]
    tank = "Viadok" + suf
    rows = con.execute("select e.t,b.name,e.feature,e.type,e.payload from event e join bot b on b.guid=e.guid where e.run_id=? and b.name in (%s)"
                       " order by e.t" % ",".join("?" * len(party)), (run, *party)).fetchall()
    stand = next((t for t, n, f, ty, p in rows if n == tank and ty == "chain" and '"chain":12' in p and '"result":"stand"' in p), None)
    if stand is None:
        print(f"== {suf}: no stand"); continue
    death = next((t for t, n, f, ty, p in rows if n == tank and ty == "died" and t >= stand), None)
    end = min(stand + span * 1000, death or 1e30)
    secs = max((end - stand) / 1000, 0.5)
    src = collections.defaultdict(lambda: [0, 0, 0, 0.0, 0.0])
    att = collections.defaultdict(set)
    heal = collections.Counter(); absorb = collections.Counter(); fb = collections.Counter()
    hp = []
    for t, n, f, ty, p in rows:
        if t < stand or t > end:
            continue
        d = J(p)
        if n == tank and f == "damage" and ty == "taken":
            key = (d.get("source", "?").rstrip(suf) if d.get("source_entry") == 0 else d.get("source", "?"), d.get("spell"))
            r = src[key]; r[0] += 1
            if d.get("outcome") in ("dodge", "parry", "miss"): r[2] += 1
            else: r[1] += 1
            r[3] += d.get("original", 0) or 0
            r[4] += d.get("health_removed", 0) or 0
            for a in (d.get("absorbs") or "").split(","):
                if ":" in a:
                    s, v = a.split(":"); absorb[int(s)] += float(v)
            if d.get("staggered"): absorb["stagger"] += d["staggered"]
            if d.get("spell") == 0:
                att[int((t - stand) // 5000)].add(d.get("source_guid"))
                fb[("front" if d.get("front") else "behind", d.get("outcome") in ("dodge", "parry", "miss"))] += 1
            if d.get("max_hp"): hp.append((t - stand, 100 * d["hp"] / d["max_hp"]))
        if f == "heal" and ty == "done" and d.get("target") == tank:
            heal[(n.removesuffix(suf), d.get("spell"))] += d.get("effective", 0) or 0
    tot = [sum(r[i] for r in src.values()) for i in range(5)]
    print(f"== {suf}: stand window {secs:.1f} s ({'tank dies' if death and death <= stand + span * 1000 else 'alive'}); taken n {tot[0]} landed {tot[1]} avoided {tot[2]}"
          f" raw {tot[3]/secs/1000:.0f}k/s removed {tot[4]/secs/1000:.0f}k/s; heal {sum(heal.values())/secs/1000:.0f}k/s;"
          f" melee front {fb[('front', True)]}/{fb[('front', True)] + fb[('front', False)]} avoided, behind {fb[('behind', True)]}/{fb[('behind', True)] + fb[('behind', False)]} avoided;"
          f" absorbs {', '.join(f'{k}:{v/secs/1000:.0f}' for k, v in absorb.most_common(4))}k/s; attackers per 5 s {[len(att[k]) for k in range(3)]}")
    for (s, a), r in sorted(src.items(), key=lambda kv: -kv[1][3])[:7]:
        print(f"   {s:26s} {a!s:8s} n {r[0]:3d} landed {r[1]:3d} avoided {r[2]:3d} raw {r[3]/secs/1000:6.0f}k/s removed {r[4]/secs/1000:6.0f}k/s")
    print("   heal: " + ", ".join(f"{s}:{sp} {v/secs/1000:.0f}" for (s, sp), v in heal.most_common(10)))
    for (s, a), r in src.items():
        pool[("n",)] += r[0]; pool[("landed",)] += r[1]; pool[("raw",)] += r[3]; pool[("removed",)] += r[4]
    for k, v in fb.items(): pool[("fb",) + k] += v
    pool[("secs",)] += secs; pool[("heal",)] += sum(heal.values())
    for (s, sp), v in heal.items():
        pool[("heal", s, sp)] += v
s = pool[("secs",)]
print(f"== pooled {s:.0f} s: swings+spells n {pool[('n',)]:.0f} landed {pool[('landed',)]:.0f} raw {pool[('raw',)]/s/1000:.0f}k/s removed {pool[('removed',)]/s/1000:.0f}k/s heal {pool[('heal',)]/s/1000:.0f}k/s")
print(f"   melee front avoided {pool[('fb','front',True)]:.0f} of {pool[('fb','front',True)]+pool[('fb','front',False)]:.0f}, behind avoided {pool[('fb','behind',True)]:.0f} of {pool[('fb','behind',True)]+pool[('fb','behind',False)]:.0f}")
print("   heal by source:spell " + ", ".join(f"{k[1]}:{k[2]} {v/s/1000:.0f}" for k, v in sorted(((k, v) for k, v in pool.items() if k[0] == 'heal' and len(k) == 3), key=lambda kv: -kv[1])[:14]))
