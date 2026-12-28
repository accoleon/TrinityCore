"""freed.py DB...: how each prisoner of a Glacial Tomb was freed: by an ability (the tomb ended with health left), by the pack's damage or by aimed damage (which gave the
larger part of what broke the tomb), or by neither (dead, or held as the strike landed); by specialization, with the seconds held. Then per ability: waves it was ready
as the wave landed, pressed in the wave, and why it was not."""
import sys, json, collections, statistics as st, re
from rates import load, hits, aims, aim_at
for db in sys.argv[1:]:
    how, sec = collections.defaultdict(collections.Counter), collections.defaultdict(list)
    ready, kept, pressed, first = collections.Counter(), collections.Counter(), collections.Counter(), collections.Counter()
    far = collections.defaultdict(list); nwaves = strikes = 0; apart = collections.Counter()
    for c, inst, key, m, mem, unit, waves, fit in load(db):
        names = {v[0]: g for g, v in mem.items()}
        rows = [(t, g, tp, json.loads(q)) for t, g, tp, q in c.execute("select t,guid,type,payload from event_row where instance_id=? and type='root_free' union all select t,0,type,payload from event_row where type='root_wave' and json_extract(payload,'$.instance_id')=? order by t", (inst, inst))]
        land = [t for t, q in c.execute("select t,payload from event_row where type='enemy_cast' and payload like '%1240280%'") if json.loads(q)["instance_id"] == inst]
        for w, tombs in waves:
            end = max(e for _, _, e, *_ in tombs); H, A = hits(c, inst, w, end + 300), aims(c, inst, w, end + 300); nwaves += 1
            strike = next((t for t in land if w + 1000 < t < w + 10500), None); strikes += strike is not None
            free = [r for r in rows if r[2] == "root_free" and w - 300 <= r[0] <= end + 700 and r[3]["cast_result"] == 0]
            wave = next((r for r in rows if r[2] == "root_wave" and abs(r[0] - w) < 1500), None)
            spots = {g: (x / 100, y / 100) for g, x, y in c.execute("select guid,x,y from member_sample where instance_id=? and t between ? and ? order by abs(t-?)", (inst, w - 600, w + 600, w)).fetchall()[::-1]}
            taken, by = set(), {}
            for u, b, e, x, y, hp in tombs:
                g = min((q for q in spots if q not in taken and q in mem), key=lambda q: (spots[q][0] - x) ** 2 + (spots[q][1] - y) ** 2, default=None)
                if g is None: continue
                taken.add(g); a = n = 0
                for h in H:
                    if h[2] == u: n += h[3]; a += h[3] if aim_at(A.get(h[1], []), h[0]) == u else 0
                k = "aimed" if a > n / 2 else "area"
                if n < .97 * hp: k = "ability" if any(r[3]["target_guid"] == g or r[1] == g for r in free) else "neither/other"
                if strike and e > strike: k = "held at strike"
                how[mem[g][2]][k] += 1; how["all"][k] += 1; sec[k].append((e - b) / 1000); how["strike waves" if strike else "waves without"][k] += 1
            for g in mem:
                if g not in taken: how[mem[g][2]]["no tomb"] += 1; how["all"]["no tomb"] += 1
            if wave:
                for item in filter(None, wave[3]["ready"].split(", ")):
                    name, spell = item.split(": ", 1); k = spell.endswith("(kept for the strike)"); spell = spell.replace(" (kept for the strike)", ""); g = names.get(name)
                    key2 = (mem[g][2] if g else "?", spell, "strike" if strike else "none")
                    ready[key2] += 1; kept[key2] += k; pressed[key2] += any(r[1] == g and r[3]["name"] == spell for r in free)
    print("==", db.split("/")[-1], "waves", nwaves, "with a strike", strikes)
    for s, v in sorted(how.items(), key=lambda q: str(q[0])): print(f"  {s}: " + ", ".join(f"{k} {n}" for k, n in v.most_common()))
    print("  seconds held, median:", {k: round(st.median(v), 1) for k, v in sec.items()})
    print("  spec, ability, wave: ready / kept for the strike / pressed"); [print("   ", *k, n, kept[k], pressed[k]) for k, n in sorted(ready.items(), key=str) if k[1] not in ("Berserker Rage", "Fade", "Death's Advance", "Vengeful Retreat")]
