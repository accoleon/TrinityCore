#!/usr/bin/env python3
"""Our party's big-pull table, the same readings as ref_table.py: windows spirit1 (first hit on the first Spirit of Hunger
245855 to its kill or the wipe, at most 60 s) and pull10 (route pull 10's chained gather, guide chain 21: the tank's first
hit after the chain begins, 46 s, cut at the wipe). Per player damage done by spell (k/s, hits, volleys = non-periodic hits
of one source and spell within 0.4 s, targets per volley), the tank's damage taken (original, after armor = damage, absorbed,
staggered, health removed), melee outcomes, the dodge/parry chance at the swing, armor; healing by spell (effective,
overheal) and the tank's healing received. Usage: ours_table.py DB RUN_ID SUFFIX"""
import collections, json, sqlite3, sys
db, run_id, suf = sys.argv[1], int(sys.argv[2]), sys.argv[3]
con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
ROLE = {"Viadok": "Brewmaster", "Tuflashor": "Feral", "Kukokarn": "Restoration", "Tretrarreis": "Arms", "Saedragliax": "Outlaw"}
party = {f"{n}{suf}": r for n, r in ROLE.items()}
tank = f"Viadok{suf}"
rows = con.execute("select e.t,b.name,e.feature,e.type,e.payload from event e join bot b on b.guid=e.guid where e.run_id=? order by e.t",
                   (run_id,)).fetchall()
start = next((t for t, n, f, ty, p in rows if n in party and ty == "keystone" and '"running"' in p), None)
if start is None:
    sys.exit(f"party {suf}: no keystone start")
J = lambda p: json.loads(p) if p.startswith("{") else {}
win = {}
# spirit1
for t, n, f, ty, p in rows:
    if n in party and f == "damage" and ty == "done" and '"target_entry":245855' in p.replace(" ", ""):
        win["spirit1"] = [(t - start) / 1000, None]; sg = J(p)["target_guid"]; break
if "spirit1" in win:
    for t, n, f, ty, p in rows:
        s = (t - start) / 1000
        if s < win["spirit1"][0] or n not in party: continue
        d = J(p)
        if f == "damage" and ty == "done" and d.get("target_guid") == sg and d.get("killed"):
            win["spirit1"][1] = s; break
    win["spirit1"][1] = min(win["spirit1"][1] or 1e9, win["spirit1"][0] + 60)
c0 = None
for t, n, f, ty, p in rows:
    if n == tank and f == "pull" and ty == "chain":
        d = J(p)
        if d.get("chain") == 21 and d.get("result") == "begin": c0 = (t - start) / 1000; break
if c0 is not None:
    for t, n, f, ty, p in rows:
        s = (t - start) / 1000
        if n == tank and s >= c0 and f == "damage" and ty == "taken" and J(p).get("source_entry"):
            win["pull10"] = [s, s + 46]; break
# wipe cut
deaths = [((t - start) / 1000, n) for t, n, f, ty, p in rows if n in party and f == "death" and ty == "died"]
for k, (a, b) in win.items():
    dd = [x for x in deaths if a <= x[0] <= b]
    if len(dd) >= 5: win[k][1] = dd[4][0]
for key, (a, b) in win.items():
    span = b - a
    print(f"===== party {suf} window {key} {a:.1f}-{b:.1f} s ({span:.1f} s); deaths in it: " + ", ".join(f"{s:.1f} {party[n]}" for s, n in deaths if a <= s <= b))
    dd = collections.defaultdict(lambda: collections.defaultdict(lambda: [0, 0, []]))
    hd = collections.defaultdict(lambda: collections.defaultdict(lambda: [0, 0]))
    rec = collections.Counter(); tk = collections.defaultdict(lambda: collections.Counter()); oc = collections.Counter(); ch = []
    for t, n, f, ty, p in rows:
        s = (t - start) / 1000
        if not a <= s <= b or n not in party: continue
        if f == "damage" and ty == "done":
            d = J(p)
            if not d.get("target_entry"): continue
            r = dd[n][(d.get("spell"), d.get("source_entry", 0))]
            r[0] += d.get("amount", 0); r[1] += 1
            if d.get("kind") in ("spell", "melee") and d.get("spell"): r[2].append((s, d.get("target_guid")))
        elif f == "heal" and ty == "done":
            d = J(p); r = hd[n][d.get("spell")]; r[0] += d.get("effective", 0); r[1] += d.get("overheal", 0)
            if d.get("target_guid", "").endswith(tank) or False: pass
        elif f == "damage" and ty == "taken" and n == tank:
            d = J(p); k = "Melee" if d.get("spell") == 0 else str(d.get("spell"))
            if d.get("spell") == 124255: k = "Stagger"
            c = tk[k]; c["original"] += d.get("original", 0); c["damage"] += d.get("damage", 0); c["absorbed"] += d.get("absorbed", 0)
            c["staggered"] += d.get("staggered", 0); c["removed"] += d.get("health_removed", 0); c["n"] += 1
            if k == "Melee":
                oc[d.get("outcome")] += 1; ch.append((d.get("dodge_pct", 0), d.get("parry_pct", 0), d.get("armor", 0)))
    # healing received by the tank: heal rows carry the target name
    for t, n, f, ty, p in rows:
        s = (t - start) / 1000
        if a <= s <= b and n in party and f == "heal" and ty == "done":
            d = J(p)
            if d.get("target") == tank: rec[(party[n], d.get("spell"))] += d.get("effective", 0)
    for n, role in party.items():
        tot = sum(r[0] for r in dd[n].values())
        print(f"-- {role}: damage {tot/1e6:.1f}M = {tot/span/1e3:.0f}k/s")
        for (sp, se), r in sorted(dd[n].items(), key=lambda kv: -kv[1][0])[:12]:
            vol, cur = [], None
            for tt, tg in sorted(r[2]):
                if cur and tt - cur[0] <= 0.4: cur[1].add(tg)
                else: cur = [tt, {tg}]; vol.append(cur)
            tpv = sum(len(v[1]) for v in vol) / len(vol) if vol else 0
            print(f"   spell {sp:>8}{'/pet '+str(se) if se else '':10s} {r[0]/1e6:7.2f}M {r[0]/span/1e3:6.0f}k/s hits {r[1]:4d} volleys {len(vol):3d} targets/volley {tpv:4.1f}")
    for n in (tank, f"Kukokarn{suf}"):
        tot = sum(r[0] for r in hd[n].values())
        print(f"-- {party[n]} healing {tot/span/1e3:.0f}k/s: " + ", ".join(f"{k} {v[0]/span/1e3:.0f}k/s (oh {v[1]/max(1,v[0]+v[1])*100:.0f}%)" for k, v in sorted(hd[n].items(), key=lambda kv: -kv[1][0])[:10]))
    print(f"-- tank healing received {sum(rec.values())/span/1e3:.0f}k/s: " + ", ".join(f"{k[0]}:{k[1]} {v/span/1e3:.0f}k/s" for k, v in rec.most_common(10)))
    for k, c in sorted(tk.items(), key=lambda kv: -kv[1]["original"]):
        print(f"   tank taken {k:10s} original {c['original']/span/1e3:6.0f}k/s after-armor {c['damage']/span/1e3:6.0f}k/s absorbed {c['absorbed']/span/1e3:6.0f}k/s staggered {c['staggered']/span/1e3:6.0f}k/s removed {c['removed']/span/1e3:6.0f}k/s n {c['n']}")
    if ch:
        print(f"   tank melee outcomes {dict(oc)}; dodge% {sum(x[0] for x in ch)/len(ch):.1f} parry% {sum(x[1] for x in ch)/len(ch):.1f} armor {sum(x[2] for x in ch)/len(ch):.0f}")
