#!/usr/bin/env python3
"""Per Essence Rend 1287434 dispel on raid finder Nek'zali (3470): the bearer's distance from the Soulcoil Well (205.8, -0.2),
the nearest non-bearer of its raid, time since applied, whether the 3 s release applied (left <= 3000 ms), and the Latent
Cultist burst 1292899 hits on non-bearers, tank bearers' positions over the debuff.

usage: rend_dispels.py <bots-events.sqlite> <label> --since-ms MS [--until-ms MS] [--verbose]
"""
import argparse, json, math, sqlite3, statistics
from collections import defaultdict

WELL = (205.8, -0.2)
REND, BURST = 1287434, 1292899
MIN_YD, CLEAR_YD, LEFT_MS = 40.0, 8.0, 3000
TOL_YD = 0.5  # a position is the nearest event row (up to 1.5 s old), not the cast tick's


def pos_at(db, guid, t, back=1500, fwd=300):
    r = db.execute("select x,y,t from event where guid=? and t between ? and ? and x is not null order by abs(t-?) limit 1",
                   (guid, t - back, t + fwd, t)).fetchone()
    return (r[0], r[1]) if r else None


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("db"); ap.add_argument("label")
    ap.add_argument("--since-ms", type=int, required=True); ap.add_argument("--until-ms", type=int, default=0)
    ap.add_argument("--verbose", action="store_true")
    a = ap.parse_args()
    db = sqlite3.connect(a.db)
    q = "select id, instance_id, opened_ms, ended_ms, result from encounter where encounter_id=3470 and opened_ms>=?"
    args = [a.since_ms]
    if a.until_ms:
        q += " and opened_ms<=?"; args.append(a.until_ms)
    rows = []
    tank_rows = []
    viol = 0
    burst_non = burst_bearer = 0
    for enc, inst, op, en, res in db.execute(q + " order by id", args).fetchall():
        players = {g: (n, (r or "").lower()) for g, n, r in db.execute("select guid,name,role from encounter_player where encounter=?", (enc,))}
        lo, hi = op, en + 3000
        apps = {}
        for ev in db.execute("select t,guid,type,payload from event where subsystem='Combat' and feature='dispel' and t between ? and ? "
                             "and guid in (%s)" % ",".join(map(str, players)), (lo, hi)):
            t, g, ty, pl = ev; p = json.loads(pl)
            if p.get("aura") != REND:
                continue
            if ty == "applied":
                apps[(g, p["app"])] = {"t": t, "guid": g, "app": p["app"], "dur": p.get("duration_ms", 15000), "cast_t": None, "end": None}
        ends = defaultdict(list)
        for ev in db.execute("select t,guid,type,payload from event where subsystem='Combat' and feature='dispel' and type in ('cast','ended') and t between ? and ? "
                             "and guid in (%s)" % ",".join(map(str, players)), (lo, hi)):
            t, g, ty, pl = ev; p = json.loads(pl)
            if p.get("aura") != REND or (g, p.get("app")) not in apps:
                continue
            ap_ = apps[(g, p["app"])]
            if ty == "cast" and p.get("result") == "removed" and not p.get("triggered") and ap_["cast_t"] is None:
                ap_["cast_t"] = t; ap_["dispeller"] = p.get("dispeller"); ap_["since"] = p.get("since_applied_ms")
            if ty == "ended":
                ap_["end"] = t; ap_["why"] = p.get("why"); ap_["age"] = p.get("age_ms")
        # bearers overlapping a time
        def bearers_at(t):
            return {x["guid"] for x in apps.values() if x["t"] <= t <= (x["end"] or x["t"] + 15500)}
        for x in sorted(apps.values(), key=lambda v: v["t"]):
            if x["cast_t"] is None:
                continue
            t = x["cast_t"]
            bp = pos_at(db, x["guid"], t)
            d_well = math.hypot(bp[0] - WELL[0], bp[1] - WELL[1]) if bp else None
            bset = bearers_at(t)
            nearest = None; near_name = None
            for g in players:
                if g in bset or g == x["guid"]:
                    continue
                if db.execute("select 1 from event where guid=? and subsystem='Combat' and feature='damage' and type='taken' and t between ? and ? limit 0", (g, t, t)).fetchone():
                    pass
                pp = pos_at(db, g, t)
                if not pp or not bp:
                    continue
                d = math.hypot(pp[0] - bp[0], pp[1] - bp[1])
                if nearest is None or d < nearest:
                    nearest, near_name = d, players[g][0]
            left = x["dur"] - (x.get("since") or 0)
            held = (d_well is None) or d_well < MIN_YD or (nearest is not None and nearest < CLEAR_YD)
            released_3s = left <= LEFT_MS
            held = (d_well is None) or d_well < MIN_YD - TOL_YD or (nearest is not None and nearest < CLEAR_YD - TOL_YD)
            ok = (not held) or released_3s
            role = players[x["guid"]][1]
            rows.append(dict(enc=enc, bearer=players[x["guid"]][0], role=role, dispeller=x.get("dispeller"), since=x.get("since"), left=left,
                             d_well=d_well, nearest=nearest, near=near_name, released_3s=released_3s, ok=ok, t=t))
            if not ok:
                viol += 1
        # tank bearers: the bearer's distance from the well over the debuff (event rows carrying its position)
        for x in sorted(apps.values(), key=lambda v: v["t"]):
            if players[x["guid"]][1] != "tank" or not x["end"]:
                continue
            ds = [math.hypot(px - WELL[0], py - WELL[1]) for (px, py) in db.execute(
                "select x,y from event where guid=? and t between ? and ? and x is not null", (x["guid"], x["t"], x["end"]))]
            if ds:
                tank_rows.append((enc, players[x["guid"]][0], x.get("why"), x.get("age"), min(ds), max(ds), ds[-1]))
        # burst hits on non-bearers
        for t, g, pl in db.execute("select t,guid,payload from event where subsystem='Combat' and feature='damage' and type='taken' and t between ? and ? "
                                   "and guid in (%s) and payload like '%%1292899%%'" % ",".join(map(str, players)), (lo, hi)):
            p = json.loads(pl)
            if p.get("spell") != BURST:
                continue
            own = any(x["guid"] == g and x["end"] and x["end"] - 2500 <= t <= x["end"] + 1500 for x in apps.values())
            if own:
                burst_bearer += 1
            else:
                burst_non += 1
    print(f"== {a.label}: pulls with Rend dispels {len(set(r['enc'] for r in rows))}, dispels {len(rows)}, violations {viol}")
    for r in rows:
        if a.verbose or not r["ok"]:
            print("  enc %d %-14s %-5s by %-12s since %s left %s well %.1f nearest %s (%s) 3s %s %s" % (r["enc"], r["bearer"], r["role"], r["dispeller"],
                  r["since"], r["left"], r["d_well"] or -1, None if r["nearest"] is None else round(r["nearest"], 1), r["near"], r["released_3s"], "" if r["ok"] else "VIOLATION"))
    dw = [r["d_well"] for r in rows if r["d_well"] is not None]
    nn = [r["nearest"] for r in rows if r["nearest"] is not None]
    sc = [r["since"] for r in rows if r["since"] is not None]
    print(f"  distance from well median {statistics.median(dw):.1f} min {min(dw):.1f}; nearest non-bearer median {statistics.median(nn):.1f} min {min(nn):.1f}; "
          f"since applied median {statistics.median(sc)} worst {max(sc)}; 3s release {sum(r['released_3s'] for r in rows)}; tank bearers dispelled {sum(r['role']=='tank' for r in rows)}")
    for tr in tank_rows:
        print('  tank bearer enc %d %s ended %s age %s ms: well distance min %.1f max %.1f last %.1f' % tr)
    print(f"  burst 1292899 hits: on bearers {burst_bearer}, on non-bearers {burst_non}")


main()
