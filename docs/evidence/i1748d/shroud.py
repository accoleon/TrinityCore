#!/usr/bin/env python3
"""Per Sentinel of Winter pull (one finder party, one fresh instance), two scopes:

  pull  - Winter's Shroud (1235829) inside the encounter window: casts begun (the Fractured Shivercore script's
          "[ms] i<instance> Fractured Shivercore <guid>: Winter's Shroud 1235829 result 0" Server.log line),
          interrupted (interrupt_outcome result=interrupted), kicks fired (interrupt what=kick), doubled (2+ kicks
          at one cast_id), wasted (interrupt_outcome not-casting / not-interruptible).
  run   - every interruptible enemy cast bar from the party's instance entry (Group.run.enter) to the encounter's
          end: begun = Combat.timeline.entry state=added source=cast_bar rows of the party (one per cast, the
          telemetry Interrupts table's definition), and the same interrupted / kicks / doubled / wasted, plus
          Group.controller.order rows by state, refusals by reason and reassignments (issued with replaces != 0).

usage: shroud.py SQLITE SERVERLOG[,SERVERLOG...] RUN_ID [RUN_ID...]   (the Server.log files of the runs' boots)
"""
import collections, json, re, sqlite3, sys

SHROUD = 1235829


def scope(con, run, players, t0, t1, spell=None):
    ph = ",".join("?" * len(players))
    rows = con.execute(f"select guid, t, type, payload from event where run_id=? and t between ? and ? and guid in ({ph}) "
                       f"and ((subsystem='Combat' and feature='rotation' and type in ('interrupt','interrupt_outcome')) "
                       f"or (subsystem='Group' and feature='controller' and type='order'))",
                       (run, t0, t1, *players)).fetchall()
    kicks = collections.Counter(); out = collections.Counter()
    states = collections.Counter(); reasons = collections.Counter(); reassigned = 0
    landed_at = set(); missed_at = []
    for guid, t, typ, payload in rows:
        p = json.loads(payload)
        if spell and p.get("spell") not in (spell, 0):
            continue
        if typ == "interrupt" and p.get("what") == "kick":
            kicks[p.get("cast_id")] += 1
        elif typ == "interrupt_outcome":
            out[p.get("result")] += 1
            if p.get("result") == "interrupted":
                landed_at.add((guid, t))
            else:
                missed_at.append((guid, t))
        elif typ == "order":
            states[p["state"]] += 1
            if p["state"] == "refused":
                reasons[p.get("reason")] += 1
            if p["state"] == "issued" and p.get("replaces"):
                reassigned += 1
    return dict(kicks=sum(kicks.values()), doubled=sum(1 for c in kicks.values() if c >= 2),
                interrupted=out["interrupted"], raw_wasted=out["not-casting"] + out["not-interruptible"],
                # a kick's second interrupt effect resolves after its first stopped the cast (same bot, same ms): not wasted
                wasted=sum(1 for key in missed_at if key not in landed_at),
                states=dict(states), reasons=dict(reasons), reassigned=reassigned)


def main():
    db, log, runs = sys.argv[1], sys.argv[2], [int(r) for r in sys.argv[3:]]
    con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
    begun = collections.defaultdict(list)   # instance -> game ms of each Winter's Shroud begun
    rx = re.compile(r"\[(\d+)\] i(\d+) Fractured Shivercore \S+: Winter's Shroud 1235829 result (\d+)")
    for path in log.split(","):
        with open(path, errors="replace") as f:
            for line in f:
                m = rx.search(line)
                if m and m.group(3) == "0":
                    begun[int(m.group(2))].append(int(m.group(1)))
    q = ",".join("?" * len(runs))
    encs = con.execute(f"select id, run_id, instance_id, opened_ms, ended_ms, result from encounter "
                       f"where encounter_id=3208 and run_id in ({q}) order by id", runs).fetchall()
    print("enc|run|inst|party|result|dur_s|deaths|PULL shroud begun|interrupted|frac|kicks|doubled|wasted|"
          "RUN castbars begun|interrupted|frac|kicks|doubled|wasted|orders by state|refused by reason|reassigned")
    tot = collections.Counter()
    for eid, run, inst, opened, ended, result in encs:
        players = [r[0] for r in con.execute("select guid from encounter_player where encounter=?", (eid,))]
        deaths = con.execute("select coalesce(sum(deaths),0) from encounter_player where encounter=?", (eid,)).fetchone()[0]
        enter = con.execute("select min(t), payload from event where run_id=? and subsystem='Group' and feature='run' and type='enter' "
                            "and json_extract(payload,'$.instance_id')=?", (run, inst)).fetchone()
        t0 = enter[0] or opened
        group = json.loads(enter[1])["group"] if enter[1] else ""
        party = int(group.rsplit("-", 1)[1], 16) if group else -1
        pull = scope(con, run, players, opened, ended + 3000, SHROUD)
        whole = scope(con, run, players, t0, ended + 3000)
        bars = con.execute("select count(*) from event where run_id=? and t between ? and ? and subsystem='Combat' and feature='timeline' "
                           "and type='entry' and json_extract(payload,'$.state')='added' and json_extract(payload,'$.source')='cast_bar' "
                           "and json_extract(payload,'$.interruptible') and json_extract(payload,'$.party')=?",
                           (run, t0, ended + 3000, party)).fetchone()[0]
        n = len(begun.get(inst, []))
        f1 = f"{pull['interrupted'] / n:.2f}" if n else "-"
        f2 = f"{whole['interrupted'] / bars:.2f}" if bars else "-"
        print(f"{eid}|{run}|{inst}|{party}|{result}|{(ended - opened) / 1000:.1f}|{deaths}|{n}|{pull['interrupted']}|{f1}|{pull['kicks']}|"
              f"{pull['doubled']}|{pull['wasted']}|{bars}|{whole['interrupted']}|{f2}|{whole['kicks']}|{whole['doubled']}|{whole['wasted']} (raw {whole['raw_wasted']})|"
              f"{whole['states']}|{whole['reasons']}|{whole['reassigned']}")
        for k, v in (("pulls", 1), ("shroud", n), ("shroud_int", pull["interrupted"]), ("shroud_kicks", pull["kicks"]),
                     ("bars", bars), ("run_int", whole["interrupted"]), ("run_kicks", whole["kicks"]),
                     ("run_doubled", whole["doubled"]), ("run_wasted", whole["wasted"]), ("run_raw_wasted", whole["raw_wasted"]), ("deaths", deaths),
                     ("dur_ms", ended - opened)):
            tot[k] += v
    if tot["pulls"]:
        print(f"TOTAL pulls {tot['pulls']}, mean duration {tot['dur_ms'] / tot['pulls'] / 1000:.1f} s, deaths {tot['deaths']}; "
              f"Winter's Shroud begun {tot['shroud']} interrupted {tot['shroud_int']} kicks {tot['shroud_kicks']}; "
              f"run cast bars {tot['bars']} interrupted {tot['run_int']} "
              f"({tot['run_int'] / tot['bars']:.2f}) kicks {tot['run_kicks']} doubled {tot['run_doubled']} wasted {tot['run_wasted']} (raw outcome rows {tot['run_raw_wasted']})"
              if tot["bars"] else "")


main()
