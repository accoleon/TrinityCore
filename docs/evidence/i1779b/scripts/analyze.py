#!/usr/bin/env python3
"""Walk-out and stand orders on raid finder Nek'zali (3470): per side and pull, from the slice's event store.

Usage: analyze.py <bots-events.sqlite> <side>=<id,id,...> [...] [--json OUT]

Per pull: kill time, deaths, Possession Barrage bursts (1292034: hits, amount + absorbed, casts = bursts / 4 volleys of
the living raid, per cast), the stand-related rows (melee 1, Hollowing Strikes 1284109), the avoidable rows (Soul
Transfer 1295085, Latent Cultist 1288554 / 1292899, Anguished Echoes 1294846), Hungering Pyre hits per landing
(Group.controller.soak). Orders of kind walk_out / stand / soak of the pull's players: issued, acknowledged, refused by
reason, final state, open with no outcome; the walk to the spot (issued -> fired, the seconds the order moves its bot,
the uptime it costs at most). Movement.owner.refused of the pull's players, by owner / asker / caller.
"""
import argparse, json, sqlite3, statistics

BOLT = 1292034
STAND_ROWS = {0: "Melee", 1284109: "Hollowing Strikes"}
AVOIDABLE = [1295085, 1288554, 1292899, 1294846]
RANK = dict(liquid=13, breath=12, soak=11, intercept=10, arena=9, walk_out=8, hazard=7, tank_swap=6, kick=5, stand=4, assist=3,
            face_hold=3, run=2, follow=1)


def med(xs):
    return statistics.median(xs) if xs else float("nan")


def pull(con, eid):
    opened, ended, result = con.execute("select opened_ms, ended_ms, result from encounter where id=?", (eid,)).fetchone()
    dur = (ended - opened) / 1000.0
    players = {g for (g,) in con.execute("select guid from encounter_player where encounter=?", (eid,))}
    marks = ",".join("?" * len(players))
    spell = lambda s: con.execute("select coalesce(sum(amount+absorbed),0), coalesce(sum(hits),0) from encounter_spell where "
                                  "encounter=? and kind='taken' and spell=?", (eid, s)).fetchone()
    bolt_amt, bolt_hits = spell(BOLT)
    # casts: the burst times, clustered (a cast's four volleys land within 4 s)
    ts = [t for (t,) in con.execute("select t from event where subsystem='Combat' and feature='damage' and type='taken' and "
                                    f"json_extract(payload,'$.spell')=? and t between ? and ? and guid in ({marks}) order by t",
                                    (BOLT, opened, ended, *players))]
    casts = 0
    last = None
    for t in ts:
        if last is None or t - last > 6000:
            casts += 1
        last = t
    deaths = con.execute("select count(*) from encounter_death where encounter=?", (eid,)).fetchone()[0]
    out = dict(encounter=eid, result=result, kill_s=dur, deaths=deaths, barrage_casts=casts, barrage_hits=bolt_hits,
               barrage_total=bolt_amt, barrage_per_cast=bolt_amt / casts if casts else 0, barrage_ks=bolt_amt / dur / 1000,
               stand_rows={n: spell(s)[0] / dur / 1000 for s, n in STAND_ROWS.items()},
               avoidable_ks=sum(spell(s)[0] for s in AVOIDABLE) / dur / 1000)
    soak = [json.loads(p) for (p,) in con.execute("select payload from event where subsystem='Group' and feature='controller' "
                                                    "and type='soak' and t between ? and ?", (opened, ended + 10000))]
    rows = con.execute("select t, json_extract(payload,'$.kind'), json_extract(payload,'$.order_id'), json_extract(payload,'$.state'), "
                       "json_extract(payload,'$.reason'), json_extract(payload,'$.role'), json_extract(payload,'$.cast_id') from event "
                       "where subsystem='Group' and feature='controller' and type='order' and t between ? and ? "
                       f"and guid in ({marks}) order by id", (opened - 2000, ended + 10000, *players)).fetchall()
    orders = {}
    for t, kind, oid, state, reason, role, cast_id in rows:
        if kind not in ("walk_out", "stand", "soak"):
            continue
        orders.setdefault((kind, oid), []).append((t, state, reason, role, cast_id))
    out["soak_casts"] = [d for d in soak if any(k == "soak" and s[0][4] == d["cast_id"] for (k, _), s in orders.items())]
    summ = {}
    for (kind, oid), states in orders.items():
        names = [s for _, s, _, _, _ in states]
        if "issued" not in names:
            continue
        k = summ.setdefault(kind, dict(orders=0, acknowledged=0, unacknowledged=0, refused={}, final={}, no_outcome=0, walk_s=[],
                                       roles={}))
        k["orders"] += 1
        role = states[0][3]
        k["roles"][role] = k["roles"].get(role, 0) + 1
        if "accepted" in names or "refused" in names:
            k["acknowledged"] += 1
        else:
            k["unacknowledged"] += 1
        for _, s, r, _, _ in states:
            if s == "refused":
                k["refused"][r] = k["refused"].get(r, 0) + 1
        _, s, r, _, _ = states[-1]
        key = s + ("{" + r + "}" if r else "")
        k["final"][key] = k["final"].get(key, 0) + 1
        if s in ("issued", "accepted", "fired"):
            k["no_outcome"] += 1
        ti = states[0][0]
        tf = next((t for t, s2, _, _, _ in states if s2 == "fired"), None)
        if tf is not None:
            k["walk_s"].append((tf - ti) / 1000.0)
    for k in summ.values():
        k["walk_s_median"] = med(k["walk_s"])
        k["walk_s_total"] = sum(k["walk_s"])
        k["walk_s"] = None
    out["orders"] = summ
    out["refusals"] = [dict(owner=o, asker=a, caller=c, count=n) for o, a, c, n in con.execute(
        "select json_extract(payload,'$.owner'), json_extract(payload,'$.asker'), json_extract(payload,'$.caller'), "
        "sum(json_extract(payload,'$.count')) from event where subsystem='Movement' and feature='owner' and type='refused' "
        f"and t between ? and ? and guid in ({marks}) group by 1,2,3", (opened, ended, *players))]
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("db")
    ap.add_argument("sides", nargs="+")
    ap.add_argument("--json")
    a = ap.parse_args()
    con = sqlite3.connect(f"file:{a.db}?mode=ro", uri=True)
    res = {}
    for side in a.sides:
        name, ids = side.split("=")
        res[name] = [pull(con, int(i)) for i in ids.split(",")]
    for name, pulls in res.items():
        print(f"== {name}")
        print("pull  kill_s deaths barrage_casts hits  total_M  per_cast_M  k/s   melee_k/s hollow_k/s avoid_k/s  pyre_hits")
        for p in pulls:
            print(f"{p['encounter']:4} {p['kill_s']:7.1f} {p['deaths']:5} {p['barrage_casts']:8} {p['barrage_hits']:9} "
                  f"{p['barrage_total']/1e6:7.2f} {p['barrage_per_cast']/1e6:10.2f} {p['barrage_ks']:6.1f} "
                  f"{p['stand_rows']['Melee']:9.1f} {p['stand_rows']['Hollowing Strikes']:10.1f} {p['avoidable_ks']:9.1f}  "
                  f"{[d['hits'] for d in p['soak_casts']]}")
        m = lambda f: med([f(p) for p in pulls])
        print(f"median {m(lambda p: p['kill_s']):6.1f} deaths {sum(p['deaths'] for p in pulls)}; barrage per cast "
              f"{m(lambda p: p['barrage_per_cast'])/1e6:.2f} M, k/s {m(lambda p: p['barrage_ks']):.1f}; melee "
              f"{m(lambda p: p['stand_rows']['Melee']):.1f} k/s, Hollowing Strikes {m(lambda p: p['stand_rows']['Hollowing Strikes']):.1f} k/s, "
              f"avoidable {m(lambda p: p['avoidable_ks']):.1f} k/s")
        for kind in ("walk_out", "stand", "soak"):
            agg = dict(orders=0, acknowledged=0, unacknowledged=0, no_outcome=0, refused={}, final={}, roles={}, walk=[], walk_total=0.0)
            for p in pulls:
                k = p["orders"].get(kind)
                if not k:
                    continue
                for f in ("orders", "acknowledged", "unacknowledged", "no_outcome"):
                    agg[f] += k[f]
                for f in ("refused", "final", "roles"):
                    for kk, v in k[f].items():
                        agg[f][kk] = agg[f].get(kk, 0) + v
                agg["walk_total"] += k["walk_s_total"]
            per = agg["walk_total"] / agg["orders"] if agg["orders"] else 0
            print(f"  {kind}: orders {agg['orders']} (roles {agg['roles']}), acknowledged {agg['acknowledged']}, unacknowledged "
                  f"{agg['unacknowledged']}, refused {agg['refused']}, final {agg['final']}, open without outcome {agg['no_outcome']}; "
                  f"walk to the spot (issued->fired) {agg['walk_total']:.1f} s in all, {per:.2f} s per order")
        ref = {}
        for p in pulls:
            for r in p["refusals"]:
                key = (r["owner"], r["asker"], r["caller"])
                ref[key] = ref.get(key, 0) + (r["count"] or 0)
        print("  Movement.owner.refused (owner(rank) refused asker(rank) at caller: count):")
        for (o, ak, c), n in sorted(ref.items(), key=lambda x: -x[1]):
            ok = RANK.get(o, 0) > RANK.get(ak, 0)
            print(f"    {o}({RANK.get(o,'?')}) refused {ak}({RANK.get(ak,'?')}) at {c}: {n}{'' if ok else '  NOT ORDERED'}")
    if a.json:
        json.dump(res, open(a.json, "w"), indent=1, default=str)


main()
