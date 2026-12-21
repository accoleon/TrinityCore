#!/usr/bin/env python3
"""i1903cd kicks.py plus the stop lane's orders on Tender casts (stop_order) and the party's stop casts in the window.
Earthwhisper Tender 241814 casts and their interrupts in the first stand window (the tank's chain 12 'stand' row -5 s
to +30 s), per party: casts begun, interrupted (and by whom), completed, kicks that landed on a caster not casting, and
the kick_unassigned reasons. Reference (Rq8vjW6TXLaMwYPA#1, stand 31 s, window 26-61 s): 5 begun, 5 interrupted (Outlaw
Kick 29.7/51.6, Arms Pummel 37.3/59.3, Feral Skull Bash 44.4), 0 completed.
Usage: kicks.py DB RUN:SUF,SUF ... [--run W.json]
--run: also the whole run window of each party (extract_by.py's start to end: key start to the first wipe): all Tender
casts begun, interrupted (by member), completed and Earth Bolt hits/damage on the party (reference route pulls 1-10:
93% interrupted, no Earth Bolt lands)."""
import json, re, sqlite3, sys
RUNWIN = None
if "--run" in sys.argv:
    i = sys.argv.index("--run"); RUNWIN = {p["suffix"]: (p["start"], p["end"]) for p in json.load(open(sys.argv[i + 1]))}; del sys.argv[i:i + 2]
from collections import Counter
con = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
names = {g: n for g, n in con.execute("select guid,name from bot")}
ROLE = (("Viadok", "Brewmaster"), ("Kukokarn", "Restoration"), ("Tuflashor", "Feral"), ("Tretrar", "Arms"), ("Saedrag", "Outlaw"))
TENDER = 241814
tot = Counter(); by_role = Counter(); why = Counter(); stop_by = Counter(); n = 0


def role(name):
    for b, r in ROLE:
        if name.startswith(b):
            return r
    return name


for spec in sys.argv[2:]:
    run, sufs = spec.split(":"); run = int(run)
    for suf in sufs.split(","):
        party = {g: nm for g, nm in names.items() if nm.endswith(suf) and any(nm.startswith(b) for b, _ in ROLE)}
        tank = [g for g, nm in party.items() if nm.startswith("Viadok")]
        if not tank:
            continue
        st = inst = None
        for t, p in con.execute("select t,payload from event where run_id=? and guid=? and feature='pull' and type='chain' order by t", (run, tank[0])):
            d = json.loads(p)
            if d.get("chain") == 12 and d.get("result") == "stand":
                st, inst = t, d["instance_id"]; break
        if not st:
            print(f"{run}:{suf} no stand"); continue
        n += 1
        a, b = st - 5000, st + 30000
        begins = [(t, json.loads(p)) for t, p in con.execute("select t,payload from event where run_id=? and type='enemy_cast_begin' and t between ? and ? and json_extract(payload,'$.instance_id')=? and json_extract(payload,'$.caster_entry')=?", (run, a, b, inst, TENDER))]
        done = con.execute("select count(*) from event where run_id=? and type='enemy_cast' and t between ? and ? and json_extract(payload,'$.instance_id')=? and json_extract(payload,'$.caster_entry')=?", (run, a, b, inst, TENDER)).fetchone()[0]
        kicks = Counter(); kick_t = []; wasted = 0
        # A landed kick also writes 'not-casting' rows in the same tick (the cast is already gone): such a row within 3 s
        # after an interrupt of the same caster is that kick, not a kick spent on a caster that was not casting.
        outs = []
        for g in party:
            for t, p in con.execute("select t,payload from event where run_id=? and guid=? and type='interrupt_outcome' and t between ? and ? and json_extract(payload,'$.victim_entry')=?", (run, g, a, b, TENDER)):
                outs.append((t, g, json.loads(p)))
        outs.sort(key=lambda r: r[0])
        for i, (t, g, d) in enumerate(outs):
            if d["result"] == "interrupted":
                kicks[role(party[g])] += 1; kick_t.append(f"{role(party[g])} {(t - st) / 1000:+.1f}")
            elif not any(d2["result"] == "interrupted" and d2["victim_guid"] == d["victim_guid"] and 0 <= t - t2 <= 3000 for t2, _, d2 in outs[:i]):
                wasted += 1
        for (p,) in con.execute("select payload from event where run_id=? and type='kick_unassigned' and t between ? and ? and json_extract(payload,'$.instance_id')=? and json_extract(payload,'$.caster_entry')=?", (run, a, b, inst, TENDER)):
            for r in re.findall(r":([a-z_]+)", json.loads(p).get("why", "")):
                why[r] += 1
        stops = Counter()
        for (p,) in con.execute("select payload from event where run_id=? and type='stop_order' and t between ? and ? and json_extract(payload,'$.instance_id')=?", (run, a, b, inst)):
            d = json.loads(p)
            if f"{TENDER}:" in d.get("casts", ""):
                stops[str(d.get("spell"))] += 1
        stop_cast = sum(con.execute("select count(*) from event where run_id=? and guid=? and type='stop_cast' and t between ? and ?", (run, g, a, b)).fetchone()[0] for g in party)
        tot.update({"stops": sum(stops.values()), "stop_cast": stop_cast})
        stop_by.update(stops)
        casters = len({d["caster_guid"] for _, d in begins})
        far = sorted(round(d.get("victim_yd", 0)) for _, d in begins)
        ints = sum(kicks.values())
        tot.update({"begun": len(begins), "interrupted": ints, "completed": done, "wasted": wasted, "casters": casters})
        by_role.update(kicks)
        print(f"{run}:{suf} Tenders {casters}, begun {len(begins)}, interrupted {ints}, completed {done}, kicks on no cast {wasted}; "
              f"kicks {sorted(kick_t, key=lambda s: float(s.split()[1]))}; stops ordered {dict(stops)}, cast {stop_cast}; victim_yd at begin {far}")
print(f"\n{n} parties: per party begun {tot['begun'] / max(1, n):.1f}, interrupted {tot['interrupted'] / max(1, n):.1f} "
      f"({tot['interrupted'] / max(1, tot['begun']):.0%}), completed {tot['completed'] / max(1, n):.1f}, kicks on no cast "
      f"{tot['wasted'] / max(1, n):.1f}, Tenders {tot['casters'] / max(1, n):.1f}")
print("interrupts by member:", dict(by_role.most_common()))
print(f"stops on Tender casts ordered {tot['stops']} (by spell {dict(stop_by.most_common())}), stop casts by the party in the window {tot['stop_cast']}")
print("kick_unassigned reasons (per member listed):", dict(why.most_common()))

if RUNWIN:
    rt = Counter(); rb = Counter()
    for spec in sys.argv[2:]:
        run, sufs = spec.split(":"); run = int(run)
        for suf in sufs.split(","):
            if suf not in RUNWIN:
                continue
            a, b = RUNWIN[suf]
            party = {g: nm for g, nm in names.items() if nm.endswith(suf) and any(nm.startswith(x) for x, _ in ROLE)}
            insts = {json.loads(p)["instance_id"] for g in party for (p,) in con.execute("select payload from event where run_id=? and guid=? and feature='pull' and type='chain' and t between ? and ? limit 1", (run, g, a, b))}
            for inst in insts:
                rt["begun"] += con.execute("select count(*) from event where run_id=? and type='enemy_cast_begin' and t between ? and ? and json_extract(payload,'$.instance_id')=? and json_extract(payload,'$.caster_entry')=?", (run, a, b, inst, TENDER)).fetchone()[0]
                rt["completed"] += con.execute("select count(*) from event where run_id=? and type='enemy_cast' and t between ? and ? and json_extract(payload,'$.instance_id')=? and json_extract(payload,'$.caster_entry')=?", (run, a, b, inst, TENDER)).fetchone()[0]
            for g in party:
                for (p,) in con.execute("select payload from event where run_id=? and guid=? and type='interrupt_outcome' and t between ? and ? and json_extract(payload,'$.victim_entry')=? and json_extract(payload,'$.result')='interrupted'", (run, g, a, b, TENDER)):
                    rt["interrupted"] += 1; rb[role(party[g])] += 1
                h = con.execute("select count(*), coalesce(sum(json_extract(payload,'$.original')),0) from event where run_id=? and guid=? and feature='damage' and type='taken' and t between ? and ? and json_extract(payload,'$.spell')=1241214", (run, g, a, b)).fetchone()
                rt["bolt_hits"] += h[0]; rt["bolt_dmg"] += h[1]
            rt["parties"] += 1
    print(f"\nwhole run windows ({rt['parties']} parties): Tender casts begun {rt['begun']}, interrupted {rt['interrupted']} "
          f"({rt['interrupted'] / max(1, rt['begun']):.0%}), completed {rt['completed']}; Earth Bolt hits on the party {rt['bolt_hits']} "
          f"for {rt['bolt_dmg'] / 1e6:.1f}M; interrupts by member {dict(rb.most_common())}")
