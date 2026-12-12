#!/usr/bin/env python3
"""Per Sentinel of Winter pull of the listed runs, filtered to the pull's own party (parallel parties share the clock):

  every Winter's Shroud (1235829) cast bar (Combat.timeline.entry added source=cast_bar) and how it ended:
    interrupted - an interrupt_outcome interrupted row at that cast (the bar's caster, inside the bar)
    completed   - the bar's removed row left <= 300 ms of the cast (it finished)
    stopped     - the bar ended earlier with no interrupt (its caster died mid-cast, or the encounter ended)
  the kicks fired at it (interrupt what=kick, by cast_id), doubled casts (2+ kicks at one cast_id), and the
  Group.controller.order chain of its caster in the bar's window (state reason by bot, `replaces` = reassigned).
  `server` is the Fractured Shivercore script's "Winter's Shroud 1235829 result 0" Server.log line count of the
  pull's instance (the raw count the bars are checked against).

usage: shroud2.py SQLITE SERVERLOG[,SERVERLOG...] RUN_ID [--names a,b,...] [--trace]
   --names: only pulls whose players' names end in one of these suffix letters
"""
import collections, json, re, sqlite3, sys

SHROUD = 1235829


def main():
    args = sys.argv[1:]
    trace = "--trace" in args
    if trace:
        args.remove("--trace")
    suffixes = None
    if "--names" in args:
        i = args.index("--names")
        suffixes = set(args[i + 1].split(","))
        del args[i:i + 2]
    db, logs, run = args[0], args[1], int(args[2])
    con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
    names = dict(con.execute("select guid, name from bot"))
    server = collections.defaultdict(list)
    rx = re.compile(r"\[(\d+)\] i(\d+) Fractured Shivercore \S+: Winter's Shroud 1235829 result (\d+)")
    for path in logs.split(","):
        with open(path, errors="replace") as f:
            for line in f:
                m = rx.search(line)
                if m and m.group(3) == "0":
                    server[int(m.group(2))].append(int(m.group(1)))
    encs = con.execute("select id, instance_id, opened_ms, ended_ms, result from encounter where encounter_id=3208 and run_id=? "
                       "order by id", (run,)).fetchall()
    print("enc|inst|party|tank|result|dur_s|deaths|server_begun|bars|interrupted|completed|stopped|frac|kicks|doubled|"
          "orders issued|refused|reassigned|missed|expired")
    tot = collections.Counter(); durs = []
    for eid, inst, opened, ended, result in encs:
        players = [r[0] for r in con.execute("select guid from encounter_player where encounter=?", (eid,))]
        pnames = [names.get(g, str(g)) for g in players]
        if suffixes and not any(n[-1] in suffixes for n in pnames):
            continue
        tank = next((n for n in pnames if n.startswith("Vorgufen")), pnames[0] if pnames else "?")
        deaths = con.execute("select coalesce(sum(deaths),0) from encounter_player where encounter=?", (eid,)).fetchone()[0]
        enter = con.execute("select payload from event where run_id=? and feature='run' and type='enter' "
                            "and json_extract(payload,'$.instance_id')=? limit 1", (run, inst)).fetchone()
        party = int(json.loads(enter[0])["group"].rsplit("-", 1)[1], 16) if enter else -1
        ph = ",".join("?" * len(players))
        ev = [(t, g, typ, json.loads(p)) for t, g, typ, p in con.execute(
            f"select t, guid, type, payload from event where run_id=? and t between ? and ? and guid in ({ph}) and "
            f"((feature='rotation' and type in ('interrupt','interrupt_outcome')) or (feature='controller' and type='order')) "
            f"order by t, id", (run, opened - 10000, ended + 3000, *players))]
        bars = con.execute("select t, json_extract(payload,'$.state'), payload from event where run_id=? and t between ? and ? "
                           "and feature='timeline' and type='entry' and json_extract(payload,'$.source')='cast_bar' "
                           "and json_extract(payload,'$.spell')=? and json_extract(payload,'$.party')=? order by t, id",
                           (run, opened, ended + 3000, SHROUD, party)).fetchall()
        open_bars = {}; done = []
        for t, state, payload in bars:
            p = json.loads(payload)
            c = p["caster_guid"]
            if state == "added":
                open_bars[c] = (t, p["land_ms"])
            elif c in open_bars:
                t0, land = open_bars.pop(c)
                done.append((t0, t, c, land, p["land_ms"]))
        for c, (t0, land) in open_bars.items():
            done.append((t0, None, c, land, None))
        counts = collections.Counter(); kicks = collections.Counter()
        for t, g, typ, p in ev:
            if typ == "interrupt" and p.get("what") == "kick" and p.get("spell") == SHROUD:
                kicks[p.get("cast_id")] += 1
        for t0, t1, c, land, left in sorted(done):
            end = t1 if t1 is not None else t0 + land
            hit = [e for e in ev if t0 - 50 <= e[0] <= end + 50 and e[2] == "interrupt_outcome"
                   and e[3].get("victim_guid") == c and e[3].get("result") == "interrupted"]
            how = "interrupted" if hit else ("completed" if left is not None and left <= 300 else "stopped")
            counts[how] += 1
            if trace:
                print(f"  enc {eid} bar +{(t0 - opened) / 1000:.1f} s caster {c} cast {land} ms: {how}"
                      + (f" (bar removed with {left} ms left)" if how != "interrupted" else ""))
                for e in ev:
                    if t0 - 9000 <= e[0] <= end + 600 and (e[3].get("caster_guid") == c or e[3].get("victim_guid") == c):
                        p = e[3]
                        if e[2] == "order":
                            desc = (f"order {p['order_id']} {p['state']} {p.get('reason') or ''} cast_id {p.get('cast_id')} "
                                    f"kick {p.get('kick_spell')} attempt {p.get('attempt')} replaces {p.get('replaces')}")
                        elif e[2] == "interrupt":
                            desc = f"kick fired cast_id {p.get('cast_id')} remaining {p.get('remaining_ms')} ms {p.get('claim')}"
                        else:
                            desc = f"outcome {p.get('result')} cast {p.get('cast')}"
                        print(f"      +{(e[0] - opened) / 1000:6.2f} {names.get(e[1], e[1])}: {desc}")
        orders = [e[3] for e in ev if e[2] == "order" and e[3].get("spell") == SHROUD and opened <= e[0] <= ended + 3000]
        st = collections.Counter(o["state"] for o in orders)
        reasons = collections.Counter(o.get("reason") for o in orders if o["state"] == "refused")
        reassigned = sum(1 for o in orders if o["state"] == "issued" and o.get("replaces"))
        nb = len(done); n_int = counts["interrupted"]
        doubled = sum(1 for v in kicks.values() if v >= 2)
        print(f"{eid}|{inst}|{party}|{tank}|{result}|{(ended - opened) / 1000:.1f}|{deaths}|{len(server.get(inst, []))}|{nb}|{n_int}|"
              f"{counts['completed']}|{counts['stopped']}|{(n_int / nb if nb else 0):.2f}|{sum(kicks.values())}|{doubled}|"
              f"{st['issued']}|{dict(reasons)}|{reassigned}|{st['missed']}|{st['expired']}")
        for k, v in (("pulls", 1), ("deaths", deaths), ("server", len(server.get(inst, []))), ("bars", nb), ("int", n_int),
                     ("completed", counts["completed"]), ("stopped", counts["stopped"]), ("kicks", sum(kicks.values())),
                     ("doubled", doubled), ("issued", st["issued"]), ("refused", st["refused"]), ("reassigned", reassigned),
                     ("missed", st["missed"]), ("expired", st["expired"])):
            tot[k] += v
        durs.append((ended - opened) / 1000)
    if tot["pulls"]:
        durs.sort()
        print(f"TOTAL pulls {tot['pulls']}, kill time mean {sum(durs) / len(durs):.1f} s median {durs[len(durs) // 2]:.1f} s "
              f"range {durs[0]:.1f}-{durs[-1]:.1f} s, deaths {tot['deaths']}; Winter's Shroud server lines {tot['server']}, bars {tot['bars']}, "
              f"interrupted {tot['int']} ({tot['int'] / tot['bars'] if tot['bars'] else 0:.2f}), completed {tot['completed']}, "
              f"stopped {tot['stopped']}, kicks {tot['kicks']}, doubled {tot['doubled']}; orders issued {tot['issued']} "
              f"refused {tot['refused']} reassigned {tot['reassigned']} missed {tot['missed']} expired {tot['expired']}")


main()
