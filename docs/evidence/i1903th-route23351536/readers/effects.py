"""effects.py ARCHIVE...: per key what each changed rule did before The Hoardmonger. drawn: the second the carried pack's gather began, the creatures
fought then and their health; held: seconds from the last pick to the last placed offering; back: orders into the healer's reach given to a member on
an errand; aside: members sent aside from a patrol while a gather was drawn; patrol: the second the patrolling Spirit of Hunger entered the fight."""
import sqlite3, json, sys
for path in sys.argv[1:]:
    c = sqlite3.connect(f"file:{path}?mode=ro", uri=True)
    for i, run, inst, st in c.execute("select id,run_id,instance_id,started_ms from keystone_run where route like '%23351536%' order by instance_id").fetchall():
        m = c.execute("select guid,name from keystone_member where keystone_run=?", (i,)).fetchall()
        g = ",".join(str(x[0]) for x in m)
        rows = [((t - st) / 1000, who, ty, json.loads(p)) for t, who, ty, p in c.execute(f"select t,guid,type,payload from event_row where run_id=? and guid in ({g}) and t between ? and ? and type in ('leftover','chain','errand','use','done','order','patrol_stand') order by t", (run, st, st + 620000))]
        boss = next((t for t, _, ty, p in rows if ty == "leftover" and p.get("result") == "boss_joined"), None)
        carry = next((t for t, _, ty, p in rows if ty == "chain" and p.get("result") == "begin" and p.get("chain", 0) > 99999), None)
        over = [p for t, _, ty, p in rows if ty == "leftover" and p.get("result") == "overlap" and carry and abs(t - carry) < .5]
        uses = [(t, p) for t, _, ty, p in rows if ty == "use" and p.get("result") == "used" and p.get("use_entry") in (244941, 245716, 245638, 245698, 245750, 245821)]
        pick, put = [t for t, p in uses if p["use_entry"] != 245821], [t for t, p in uses if p["use_entry"] == 245821]
        errand, back = {}, 0
        for t, who, ty, p in rows:
            if ty == "order" and p.get("kind") == "gate" and p.get("errand") is not None:
                errand[who] = p.get("state") in ("issued", "accepted")
            if ty == "order" and p.get("kind") == "place" and p.get("need") == "reach" and p.get("state") == "issued" and errand.get(who):
                back += 1
        draws, aside = [], 0
        on = False
        for t, _, ty, p in rows:
            if ty == "chain" and p.get("result") == "begin": on = True
            if ty == "chain" and p.get("result") == "stand": on = False
            aside += on and ty == "patrol_stand" and str(p.get("result")).startswith("moved")
        pat = c.execute("select min(cc.begin_ms) from creature_combat cc join unit u on u.id=cc.unit where cc.run_id=? and cc.instance_id=? and u.entry=245855 and u.guid like '%00000000BB'", (run, inst)).fetchone()[0]
        f = lambda x: "-" if x is None else f"{x:.0f}"
        print(f"{m[0][1][-2:]} drawn {f(carry)} beside {over[0].get('creatures') if over else '-'} creatures with {over[0].get('fought_health', 0) if over else 0:.1f} of a creature's health; "
              f"last pick {f(max(pick, default=None))} last placed {f(max(put, default=None))} ({len(pick)}/{len(put)}); back {back}; aside {aside}; patrol {f((pat - st) / 1000 if pat else None)}; boss {f(boss)}")
