#!/usr/bin/env python3
"""Route pull 10 (guide chain 21) per staged party against the reference Rq8vjW6TXLaMwYPA#1 (route pull 10 tagged at 114.0 s,
the stand at 122.5 s, no melee swing on the tank in 107-122.5 s, packs reaching the stand at 122.5 / 123.6 / 125.6 s, Spear
Hand Strike on a Tender's Earth Bolt at 122.83 s, The Hoardmonger pulled at 270 s). Times from the keystone start.

Per party: chain 21 begin; first draw (s after begin); gather = begin -> the stand (the `stand` row, else collapse_begin);
movement abilities before the first draw / in the gather; defers; melee swings on the tank in the gather (landed); the
stand: members' wait distance, creatures fighting, tank health; arrival = each creature's first melee swing on the tank
from the stand start (s; n, first, median, last); Earth Bolt 1241214 in the gather and the stand's first 10 s: casts begun,
kicked, health removed from the party; tank death after the stand start; party deaths up to 60 s after the stand; the
healer's Surging Totem / Riptide / Earth Shield and the tank's Fortifying Brew / Celestial Infusion / Purifying Brew in
the stand's first 10 s (s after the stand); The Hoardmonger pull and kill.
i1903bu: the chain is an argument (12 = the first gather, route pulls 1-8; 21 = route pull 10), and the tag and stand rows
of the guide's `stand chain` line are printed per party (tagger's tag/tagged/tag_done times, stand_clear time, stand kind).
Usage: stand_table.py DB RUN CHAIN SUFFIX..."""
import json, sqlite3, statistics, sys

db, run, CHAIN = sys.argv[1], int(sys.argv[2]), int(sys.argv[3])
con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
NAMES = ["Viadok", "Kukokarn", "Tuflashor", "Tretrarreis", "Saedragliax"]
EARTH_BOLT = 1241214
HEALER = {444995: "Surging", 61295: "Riptide", 974: "EShield"}
TANK = {115203: "Fort", 1241059: "CelInf", 119582: "Purify", 116705: "SHS"}
J = lambda p: json.loads(p) if p and p.startswith("{") else {}

print("party | begin s | first draw | gather s | moves before draw / in gather | defers | swings (landed) | stand: members yd, fighting, tank hp"
      " | arrival s (n, first, median, last) | Earth Bolt cast/kicked/removed | tank after stand | deaths | stand 10 s: healer ; tank | Hoardmonger | stand kind | stand rows (s after begin)")
for suf in sys.argv[4:]:
    party = {n + suf for n in NAMES}
    tank, healer = "Viadok" + suf, "Kukokarn" + suf
    rows = con.execute("select e.t,b.name,e.feature,e.type,e.payload from event e join bot b on b.guid=e.guid where e.run_id=? and b.name in (%s)"
                       " order by e.t" % ",".join("?" * len(party)), (run, *party)).fetchall()
    start = next((t for t, n, f, ty, p in rows if ty == "keystone" and '"running"' in p), None)
    if start is None:
        print(suf, "| no keystone start")
        continue
    inst = next((J(p).get("instance_id") for t, n, f, ty, p in rows if ty == "keystone" and '"running"' in p), None)
    S = lambda t: (t - start) / 1000
    c0 = first = stand = tdeath = None
    st = {}
    defers = 0
    moves_pre, moves_in = [], []
    sw = [0, 0]
    for t, n, f, ty, p in rows:
        d = J(p)
        if n == tank and ty == "chain" and d.get("chain") == CHAIN:
            r = d.get("result")
            if r == "begin" and c0 is None:
                c0 = t
            elif c0 and r == "draw" and first is None:
                first = t
            elif c0 and r == "defer":
                defers += 1
            elif c0 and r == "stand" and stand is None:
                stand = t
                st["members_yd"] = d.get("members_yd")
            elif c0 and r in ("collapse_begin", "collapsed", "collapse_bound", "gathered") and "fighting" not in st:
                if stand is None:
                    stand = t
                st["fighting"] = d.get("fighting")
                st["hp"] = d.get("tank_hp_pct")
        if c0 and stand is None and n == tank:
            if ty == "move_ability" and d.get("result") == "ok":
                (moves_pre if first is None else moves_in).append(d.get("name"))
            if f == "damage" and ty == "taken" and d.get("spell") == 0:
                sw[0] += 1
                if d.get("outcome") not in ("dodge", "parry", "miss"):
                    sw[1] += 1
    if c0 is None:
        print(f"{suf} | no chain {CHAIN} | deaths {len([1 for r in rows if r[3] == 'died'])}")
        continue
    end = stand or c0 + 45000
    arrive = {}
    bolts = [0, 0, 0]
    deaths = []
    heal_casts, tank_casts = [], []
    for t, n, f, ty, p in rows:
        d = J(p)
        if stand and n == tank and f == "damage" and ty == "taken" and d.get("spell") == 0 and stand <= t <= stand + 15000:
            arrive.setdefault(d.get("source_guid"), (t - stand) / 1000)
        if c0 <= t <= end + 10000:
            if f == "damage" and ty == "taken" and d.get("spell") == EARTH_BOLT:
                bolts[2] += d.get("health_removed", 0)
            if ty == "interrupt" and d.get("spell") == EARTH_BOLT:
                bolts[1] += 1
        if stand and stand <= t <= stand + 10000 and f == "rotation" and ty == "cast":
            if n == healer and d.get("spell") in HEALER:
                heal_casts.append(f"{HEALER[d['spell']]} {(t - stand) / 1000:.1f}")
            if n == tank and d.get("spell") in TANK:
                tank_casts.append(f"{TANK[d['spell']]} {(t - stand) / 1000:.1f}")
        if ty == "died" and t >= c0:
            deaths.append((t, n[:-1]))
            if n == tank and stand and tdeath is None and t >= stand:
                tdeath = t
    tagrows = [f"{d.get('result')}{'(' + d['name'] + ')' if d.get('name') and d.get('result') in ('tag', 'tagged', 'tag_skip') else ''} {(t - c0) / 1000:.1f}"
               for t, n, f, ty, p in rows for d in [J(p)] if ty == "chain" and d.get("chain") == CHAIN and t >= c0
               and d.get("result") in ("stand_plan", "tag", "tagged", "tag_done", "tag_skip", "tag_handback", "stand_clear")]
    kind = next((J(p).get("kind") for t, n, f, ty, p in rows if ty == "chain" and J(p).get("chain") == CHAIN and J(p).get("result") == "stand" and t >= c0), None)
    for t, ty, p in con.execute("select t,type,payload from event where run_id=? and type='enemy_cast_begin' and t between ? and ?", (run, c0, end + 10000)):
        d = J(p)
        if d.get("instance_id") == inst and d.get("spell") == EARTH_BOLT:
            bolts[0] += 1
    hm = None
    for e in con.execute("select name,opened_ms,ended_ms,result from encounter where run_id=? and instance_id=? order by opened_ms", (run, inst)):
        if "Hoardmonger" in (e[0] or "") and hm is None:
            hm = f"{S(e[1]):.0f}, {e[3]} {(e[2] - e[1]) / 1000:.1f}" if e[2] else f"{S(e[1]):.0f}, open"
    a = sorted(arrive.values())
    arr = f"{len(a)}, {a[0]:.1f}, {statistics.median(a):.1f}, {a[-1]:.1f}" if a else "-"
    window = [n for t, n in deaths if stand is None or t <= stand + 60000]
    print(f"{suf} | {S(c0):.0f} | " + (f"{(first - c0) / 1000:.1f}" if first else "-")
          + (f" | {(stand - c0) / 1000:.1f}" if stand else " | -")
          + f" | {','.join(moves_pre) or '-'} / {','.join(moves_in) or '-'} | {defers} | {sw[0]} ({sw[1]})"
          + f" | {st.get('members_yd', '-') if st.get('members_yd') is None else round(st['members_yd'])}, {st.get('fighting')}, "
          + (f"{round(st['hp'])}%" if st.get("hp") is not None else "-")
          + f" | {arr} | {bolts[0]}/{bolts[1]}/{bolts[2] / 1e6:.2f}M"
          + f" | {'dies %.1f s' % ((tdeath - stand) / 1000) if tdeath else 'alive'} | {len(window)} {sorted(set(window))}"
          + f" | {', '.join(heal_casts) or '-'} ; {', '.join(tank_casts) or '-'} | {hm} | {kind} | {'; '.join(tagrows) or '-'}")
