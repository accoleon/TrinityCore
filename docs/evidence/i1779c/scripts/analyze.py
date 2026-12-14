#!/usr/bin/env python3
"""Raging Crosswinds (1285425/1285453 -> 1285616 on every player within 8 yd of the bearer at expiry) on raid finder
Sszorak (3420): ours per side against the reference kills, the spread/stack orders and the movement owner refusals.

Usage: analyze.py <bots-events.sqlite> <side>=<id,id,...> [...] --ref-events <wcl-ref events --json> [--json OUT]

Ours, per pull (encounter id): a wave is the 1285616 hits within 3 s of each other; bearers per wave = the players the
tick 1312219 hit in the 8 s before it; hits per wave, damage per hit (damage + absorbed), % of max health per hit, total per
kill. Reference per kill: the same from Warcraft Logs' events (amount + absorbed).
Avoidable damage (by position): Ravage 1277101 and Mutilate 1285999 (frontal cones) from the encounter_spell `taken` rows.
Orders: kind spread / stack Group.controller.order rows of the pull's players: acknowledgement, final state, hits and
other_hits on the outcome row, walk (issued -> fired) and the issue-to-outcome window.
"""
import argparse
import json
import sqlite3
import statistics

BLAST, TICK = 1285616, 1312219
AVOIDABLE = [1277101, 1285999]
RANK = dict(liquid=13, breath=12, soak=11, intercept=10, arena=9, walk_out=8, hazard=7, tank_swap=6, kick=5, stand=4, assist=3,
            face_hold=3, run=2, follow=1)


def med(xs):
    xs = [x for x in xs if x is not None]
    return statistics.median(xs) if xs else float("nan")


def waves_of(times, gap=3.0):
    out = []
    for t in sorted(times):
        if out and t - out[-1][-1] <= gap:
            out[-1].append(t)
        else:
            out.append([t])
    return out


def ours(con, eid):
    opened, ended, result = con.execute("select opened_ms, ended_ms, result from encounter where id=?", (eid,)).fetchone()
    dur = (ended - opened) / 1000.0
    players = {g for (g,) in con.execute("select guid from encounter_player where encounter=?", (eid,))}
    rows = con.execute(
        "select t, guid, json_extract(payload,'$.spell'), json_extract(payload,'$.damage'), json_extract(payload,'$.absorbed'), "
        "json_extract(payload,'$.max_hp') from event where subsystem='Combat' and feature='damage' and type='taken' "
        "and t between ? and ? and json_extract(payload,'$.spell') in (?,?)", (opened, ended + 1000, BLAST, TICK)).fetchall()
    rows = [r for r in rows if r[1] in players]
    blasts = [r for r in rows if r[2] == BLAST]
    ticks = [r for r in rows if r[2] == TICK]
    waves = []
    for w in waves_of([r[0] / 1000.0 for r in blasts]):
        lo, hi = w[0] * 1000 - 500, w[-1] * 1000 + 500
        hits = [r for r in blasts if lo <= r[0] <= hi]
        bearers = {r[1] for r in ticks if lo - 9000 <= r[0] <= hi}
        amounts = [(r[3] or 0) + (r[4] or 0) for r in hits]
        others = [r for r in hits if r[1] not in bearers]
        waves.append(dict(t=round((w[0] * 1000 - opened) / 1000.0, 1), bearers=len(bearers), hits=len(hits), other_hits=len(others),
                          total=sum(amounts), per_hit=med(amounts)))
    amounts = [(r[3] or 0) + (r[4] or 0) for r in blasts]
    pct = [100.0 * ((r[3] or 0) + (r[4] or 0)) / r[5] for r in blasts if r[5]]
    deaths = con.execute("select count(*) from encounter_death where encounter=?", (eid,)).fetchone()[0]
    avoid = {}
    for s in AVOIDABLE:
        avoid[s] = con.execute("select coalesce(sum(amount+absorbed),0) from encounter_spell where encounter=? and kind='taken' and spell=?",
                               (eid, s)).fetchone()[0]
    return dict(encounter=eid, result=result, duration_s=round(dur, 1), deaths=deaths, waves=waves, blast_hits=len(blasts),
                blast_per_hit=med(amounts), blast_pct=med(pct), blast_total=sum(amounts),
                hits_per_wave=med([w["hits"] for w in waves]), other_hits_per_wave=med([w["other_hits"] for w in waves]),
                per_wave_total=med([w["total"] for w in waves]),
                avoidable=avoid, avoidable_kps=sum(avoid.values()) / dur / 1000.0)


def orders(con, eid):
    opened, ended = con.execute("select opened_ms, ended_ms from encounter where id=?", (eid,)).fetchone()
    players = sorted({g for (g,) in con.execute("select guid from encounter_player where encounter=?", (eid,))})
    marks = ",".join("?" * len(players))
    out = dict(orders=0, kinds={}, accepted=0, refused={}, unacknowledged=0, no_outcome=0, final={}, replaced=0, hits=0, other_hits=0,
               walk_s=[], window_s=[], refusals=[])
    rows = con.execute(
        "select t, json_extract(payload,'$.order_id'), json_extract(payload,'$.state'), json_extract(payload,'$.reason'), "
        "json_extract(payload,'$.replaces'), json_extract(payload,'$.kind'), json_extract(payload,'$.hits'), "
        "json_extract(payload,'$.other_hits') from event where subsystem='Group' and feature='controller' and type='order' "
        "and json_extract(payload,'$.kind') in ('spread','stack') and t between ? and ? "
        f"and guid in ({marks}) order by id", (opened, ended + 10000, *players)).fetchall()
    by = {}
    for t, oid, state, reason, replaces, kind, hits, other in rows:
        by.setdefault(oid, []).append((t, state, reason, replaces, kind, hits, other))
    for oid, states in by.items():
        names = [s[1] for s in states]
        if "issued" not in names:
            continue
        out["orders"] += 1
        out["kinds"][states[0][4]] = out["kinds"].get(states[0][4], 0) + 1
        if states[0][3]:
            out["replaced"] += 1
        if "accepted" in names:
            out["accepted"] += 1
        for s in states:
            if s[1] == "refused":
                out["refused"][s[2]] = out["refused"].get(s[2], 0) + 1
        if "accepted" not in names and "refused" not in names:
            out["unacknowledged"] += 1
        last = states[-1]
        key = f"{last[1]}{'{' + last[2] + '}' if last[2] else ''}"
        out["final"][key] = out["final"].get(key, 0) + 1
        if last[1] in ("issued", "accepted", "fired"):
            out["no_outcome"] += 1
        if last[1] in ("landed", "missed"):
            out["hits"] += last[5] or 0
            out["other_hits"] += last[6] or 0
        t_issued = states[0][0]
        fired = [s[0] for s in states if s[1] == "fired"]
        if fired:
            out["walk_s"].append((fired[0] - t_issued) / 1000.0)
        if last[1] in ("landed", "missed"):
            out["window_s"].append((last[0] - t_issued) / 1000.0)
    for o, a, c, n in con.execute(
            "select json_extract(payload,'$.owner'), json_extract(payload,'$.asker'), json_extract(payload,'$.caller'), "
            "sum(json_extract(payload,'$.count')) from event where subsystem='Movement' and feature='owner' and type='refused' "
            f"and t between ? and ? and guid in ({marks}) group by 1,2,3", (opened, ended, *players)):
        out["refusals"].append(dict(owner=o, asker=a, caller=c, count=n, ordered=RANK.get(o, 0) > RANK.get(a, 0)))
    return out


def reference(path):
    d = json.load(open(path))
    kills = []
    for k in d["kills"]:
        ev = k["events"]
        blasts = [e for e in ev if e["type"] == "damage" and e["ability"] == BLAST]
        applies = [e for e in ev if e["type"] == "applydebuff" and e["ability"] in (1285425, 1285453)]
        waves = []
        for w in waves_of([e["t_s"] for e in blasts]):
            hits = [e for e in blasts if w[0] - 0.5 <= e["t_s"] <= w[-1] + 0.5]
            bearers = {e["target"] for e in applies if w[0] - 9.0 <= e["t_s"] <= w[0]}
            amounts = [e.get("amount", 0) + e.get("absorbed", 0) for e in hits]
            waves.append(dict(t=w[0], bearers=len(bearers), hits=len(hits), other_hits=sum(1 for e in hits if e["target"] not in bearers),
                              total=sum(amounts)))
        amounts = [e.get("amount", 0) + e.get("absorbed", 0) for e in blasts]
        kills.append(dict(kill=f"{k['report']}#{k['fight']}", duration_s=k["duration_s"], waves=waves, blast_hits=len(blasts),
                          blast_per_hit=med(amounts), blast_total=sum(amounts),
                          hits_per_wave=med([w["hits"] for w in waves]), other_hits_per_wave=med([w["other_hits"] for w in waves]),
                          per_wave_total=med([w["total"] for w in waves])))
    return kills


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("db")
    ap.add_argument("sides", nargs="+")
    ap.add_argument("--ref-events", required=True)
    ap.add_argument("--json")
    a = ap.parse_args()
    con = sqlite3.connect(f"file:{a.db}?mode=ro", uri=True)
    ref = reference(a.ref_events)
    out = dict(reference=ref, sides={})
    rmed = {k: med([r[k] for r in ref]) for k in ("blast_per_hit", "blast_total", "hits_per_wave", "other_hits_per_wave", "per_wave_total",
                                                   "duration_s")}
    print("reference (Warcraft Logs, six execution-ranked raid finder kills):")
    for r in ref:
        print(f"  {r['kill']:22} {r['duration_s']:6.1f} s  waves {len(r['waves'])}  hits/wave {r['hits_per_wave']:5.1f}  "
              f"others/wave {r['other_hits_per_wave']:4.1f}  per hit {r['blast_per_hit'] / 1e3:6.1f} k  per wave {r['per_wave_total'] / 1e6:5.2f} M  "
              f"per kill {r['blast_total'] / 1e6:5.2f} M  bearers {[w['bearers'] for w in r['waves']]}")
    print(f"  median: hits/wave {rmed['hits_per_wave']:.1f}, others/wave {rmed['other_hits_per_wave']:.1f}, per hit {rmed['blast_per_hit'] / 1e3:.1f} k, "
          f"per wave {rmed['per_wave_total'] / 1e6:.2f} M, per kill {rmed['blast_total'] / 1e6:.2f} M, kill {rmed['duration_s']:.1f} s")
    print()
    for arg in a.sides:
        side, ids = arg.split("=")
        ids = [int(x) for x in ids.split(",")]
        pulls = [ours(con, e) for e in ids]
        ords = [orders(con, e) for e in ids]
        out["sides"][side] = dict(pulls=pulls, orders=ords)
        print(f"== {side} (encounters {ids})")
        for p, o in zip(pulls, ords):
            print(f"  enc {p['encounter']:3} {p['result']:5} {p['duration_s']:6.1f} s deaths {p['deaths']}  waves "
                  + " ".join(f"[{w['t']}s b{w['bearers']} h{w['hits']} o{w['other_hits']} {w['total'] / 1e6:.2f}M]" for w in p["waves"])
                  + f"  per hit {p['blast_per_hit'] / 1e3:.1f} k ({p['blast_pct']:.1f}% hp)  per kill {p['blast_total'] / 1e6:.2f} M"
                  + f"  avoidable {p['avoidable_kps']:.1f} k/s")
            if o["orders"]:
                print(f"           orders {o['orders']} {o['kinds']} accepted {o['accepted']} refused {o['refused']} unacked {o['unacknowledged']} "
                      f"replaced {o['replaced']} final {o['final']} no_outcome {o['no_outcome']} hits {o['hits']} other_hits {o['other_hits']} "
                      f"walk {med(o['walk_s']):.1f} s window {med(o['window_s']):.1f} s")
            for r in o["refusals"]:
                print(f"           refused move: {r['owner']} over {r['asker']} ({r['caller']}) x{r['count']}{'' if r['ordered'] else '  NOT IN RANK ORDER'}")
        m = {k: med([p[k] for p in pulls]) for k in ("duration_s", "blast_per_hit", "blast_total", "hits_per_wave", "other_hits_per_wave",
                                                      "per_wave_total", "avoidable_kps", "blast_pct")}
        allw = [w for p in pulls for w in p["waves"]]
        print(f"  median: kill {m['duration_s']:.1f} s; hits/wave {m['hits_per_wave']:.1f} ({m['hits_per_wave'] / rmed['hits_per_wave']:.2f}); "
              f"others/wave {m['other_hits_per_wave']:.1f}; per hit {m['blast_per_hit'] / 1e3:.1f} k ({m['blast_per_hit'] / rmed['blast_per_hit']:.2f}); "
              f"per wave {m['per_wave_total'] / 1e6:.2f} M ({m['per_wave_total'] / rmed['per_wave_total']:.2f}); "
              f"per kill {m['blast_total'] / 1e6:.2f} M ({m['blast_total'] / rmed['blast_total']:.2f}); avoidable {m['avoidable_kps']:.1f} k/s; "
              f"deaths {sum(p['deaths'] for p in pulls)}; kills {sum(1 for p in pulls if p['result'] == 'kill')}/{len(pulls)}; waves {len(allw)}")
        nwaves = int(med([len(p["waves"]) for p in pulls]))
        same = [r["blast_total"] for r in ref if len(r["waves"]) == nwaves]
        if same:
            print(f"  per kill against the reference kills with the same {nwaves} waves ({len(same)} kills, median {med(same) / 1e6:.2f} M): "
                  f"{m['blast_total'] / med(same):.2f}; worst pull {max(p['blast_total'] for p in pulls) / med(same):.2f}, "
                  f"best {min(p['blast_total'] for p in pulls) / med(same):.2f}; per wave worst "
                  f"{max(w['total'] for p in pulls for w in p['waves']) / rmed['per_wave_total']:.2f}, best "
                  f"{min(w['total'] for p in pulls for w in p['waves']) / rmed['per_wave_total']:.2f}")
        tot = dict(orders=sum(o["orders"] for o in ords), accepted=sum(o["accepted"] for o in ords), unacked=sum(o["unacknowledged"] for o in ords),
                   no_outcome=sum(o["no_outcome"] for o in ords), replaced=sum(o["replaced"] for o in ords))
        final, refused = {}, {}
        for o in ords:
            for k, v in o["final"].items():
                final[k] = final.get(k, 0) + v
            for k, v in o["refused"].items():
                refused[k] = refused.get(k, 0) + v
        walks = [w for o in ords for w in o["walk_s"]]
        windows = [w for o in ords for w in o["window_s"]]
        print(f"  orders: {tot} refused {refused} final {final}; walk (issued->fired) median {med(walks):.1f} s, max "
              f"{max(walks) if walks else float('nan'):.1f} s; issued->outcome median {med(windows):.1f} s")
        print()
    if a.json:
        json.dump(out, open(a.json, "w"), indent=1, default=str)


if __name__ == "__main__":
    main()
