#!/usr/bin/env python3
"""Hungering Pyre (1289855) and Slithering Flame (1294933) on raid finder Nek'zali (3470): ours per side against the
reference kills.

Usage: analyze.py <bots-events.sqlite> <side>=<id,id,...> [<side>=<ids> ...] --ref-events <wcl-ref events --json>
       --ref-dir <docs/reference/wcl> [--json OUT]

Ours, per pull (encounter id):
  pyre casts and hits per cast: the boss script's `hungering_pyre` encounter notes ("N soaker(s), Slithering Flame on M
  player(s)"); damage per target = damage + absorbed of each Combat.damage.taken hit; % of max health = that over the
  victim's max_hp in the same event; the per-kill total = the sum. A Slithering Flame target is one victim in one
  volley (the events after a pyre note, up to the next note); its damage is the sum of its ticks.
Reference, per kill: the same from Warcraft Logs' events (amount + absorbed); max health = the player's stamina in the
  stored reference .json times the health per stamina our bots show (median of max_hp / stamina over our pulls' victims).
Avoidable damage (by position): Soul Transfer 1295085, Latent Cultist 1288554 / 1292899, Anguished Echoes 1294846; per
  kill and per second (amount + absorbed) from the encounter_spell `taken` rows and the reference's damage_taken.
"""
import argparse
import json
import sqlite3
import statistics
from pathlib import Path

PYRE, FLAME = 1289855, 1294933
AVOIDABLE = [1295085, 1288554, 1292899, 1294846]


def med(xs):
    return statistics.median(xs) if xs else float("nan")


def ours(db, ids):
    con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
    pulls = []
    stam_ratio = []
    for eid in ids:
        opened, ended, result = con.execute("select opened_ms, ended_ms, result from encounter where id=?", (eid,)).fetchone()
        dur = (ended - opened) / 1000.0
        notes = con.execute("select t_ms, value, text from encounter_note where encounter=? and key='hungering_pyre' order by t_ms",
                            (eid,)).fetchall()
        hits = [int(v) for _, v, _ in notes]
        flamed = [int(t.split("Slithering Flame on ")[1].split()[0]) for _, _, t in notes]
        # the pull's players
        guids = {g for (g,) in con.execute("select guid from encounter_player where encounter=?", (eid,))}
        rows = con.execute(
            "select t, guid, json_extract(payload,'$.spell'), json_extract(payload,'$.damage'), json_extract(payload,'$.absorbed'), "
            "json_extract(payload,'$.max_hp') from event where subsystem='Combat' and feature='damage' and type='taken' "
            "and t between ? and ? and json_extract(payload,'$.spell') in (?,?)", (opened, ended, PYRE, FLAME)).fetchall()
        note_t = [opened + t for t, _, _ in notes]
        pyre_hit, pyre_pct, flame_vol = [], [], {}
        pyre_total = flame_total = 0
        for t, g, spell, dmg, absb, mhp in rows:
            amount = (dmg or 0) + (absb or 0)
            # a victim of another pull's instance: only this encounter's time window and players
            if g not in guids:
                continue
            if spell == PYRE:
                pyre_total += amount
                pyre_hit.append(amount)
                if mhp:
                    pyre_pct.append(100.0 * amount / mhp)
            else:
                flame_total += amount
                vol = sum(1 for nt in note_t if nt <= t + 1000) - 1
                key = (g, vol)
                a, m = flame_vol.get(key, (0, mhp))
                flame_vol[key] = (a + amount, m or mhp)
        flame_target = [a for a, _ in flame_vol.values()]
        flame_pct = [100.0 * a / m for a, m in flame_vol.values() if m]
        deaths = con.execute("select count(*) from encounter_death where encounter=?", (eid,)).fetchone()[0]
        avoid = {}
        for s in AVOIDABLE:
            r = con.execute("select coalesce(sum(amount+absorbed),0) from encounter_spell where encounter=? and kind='taken' and spell=?",
                            (eid, s)).fetchone()[0]
            avoid[s] = r
        pulls.append(dict(encounter=eid, result=result, duration_s=dur, deaths=deaths, pyre_casts=len(notes), hits_per_cast=hits,
                          flamed_per_cast=flamed, pyre_hits=len(pyre_hit), pyre_per_target=med(pyre_hit), pyre_pct=med(pyre_pct),
                          pyre_total=pyre_total, flame_targets=len(flame_vol), flame_per_target=med(flame_target),
                          flame_pct=med(flame_pct), flame_total=flame_total, avoidable=avoid,
                          avoidable_total=sum(avoid.values()), avoidable_kps=sum(avoid.values()) / dur / 1000.0))
    # health per stamina of our victims
    for eid in ids:
        stam = {}
        for g, p in con.execute("select guid, payload from event where subsystem='Encounter' and feature='pull' and type='stats' "
                                "and json_extract(payload,'$.encounter')=?", (eid,)):
            stam[g] = json.loads(p)["stamina"]
        opened, ended = con.execute("select opened_ms, ended_ms from encounter where id=?", (eid,)).fetchone()
        for g, mhp in con.execute("select guid, max(json_extract(payload,'$.max_hp')) from event where subsystem='Combat' and "
                                  "feature='damage' and type='taken' and t between ? and ? and json_extract(payload,'$.spell') in (?,?) "
                                  "group by guid", (opened, ended, PYRE, FLAME)):
            if g in stam and stam[g] and mhp:
                stam_ratio.append(mhp / stam[g])
    return pulls, med(stam_ratio)


def reference(events_json, ref_dir, hp_per_stamina):
    ev = json.load(open(events_json))
    refs = {}
    for f in Path(ref_dir).glob("3470-raid-finder-nekzali*.json"):
        d = json.load(open(f))
        refs[(d["report"], d["fight"])] = d
    kills = []
    for k in ev["kills"]:
        d = refs.get((k["report"], k["fight"]))
        stam = {}
        if d:
            for p in d["players"]:
                stam[f'{p["spec"]}#{p["actor_id"]}'] = (p.get("stats") or {}).get("stamina")
        pyre = [e for e in k["events"] if e["type"] == "damage" and e["ability"] == PYRE]
        flame = [e for e in k["events"] if e["type"] == "damage" and e["ability"] == FLAME]
        # volleys: pyre hits cluster within a second; a flame tick belongs to the last pyre volley before it
        vols = []
        for e in sorted(pyre, key=lambda e: e["t_s"]):
            if not vols or e["t_s"] - vols[-1] > 5:
                vols.append(e["t_s"])
        hits_per_cast = [sum(1 for e in pyre if v <= e["t_s"] < v + 5) for v in vols]
        amt = lambda e: (e.get("amount") or 0) + (e.get("absorbed") or 0)
        pyre_t = [amt(e) for e in pyre]
        pyre_pct = [100.0 * amt(e) / (stam[e["target"]] * hp_per_stamina) for e in pyre if stam.get(e["target"])]
        fv = {}
        for e in flame:
            vol = sum(1 for v in vols if v <= e["t_s"] + 1) - 1
            fv[(e["target"], vol)] = fv.get((e["target"], vol), 0) + amt(e)
        flame_pct = [100.0 * a / (stam[t] * hp_per_stamina) for (t, _), a in fv.items() if stam.get(t)]
        avoid_total = 0
        if d:
            # Warcraft Logs' damage-taken amount (the column telemetry --ref compares with our amount + absorbed)
            for spell, row in ((d.get("damage_taken") or {}).get("by_spell") or {}).items():
                if int(spell) in AVOIDABLE:
                    avoid_total += row.get("amount") or 0
        kills.append(dict(kill=f'{k["report"]}#{k["fight"]}', duration_s=k["duration_s"], pyre_casts=len(vols),
                          hits_per_cast=hits_per_cast, flamed_per_cast=[sum(1 for (t, v) in fv if v == i) for i in range(len(vols))],
                          pyre_per_target=med(pyre_t), pyre_pct=med(pyre_pct), pyre_total=sum(pyre_t),
                          flame_targets=len(fv), flame_per_target=med(list(fv.values())), flame_pct=med(flame_pct),
                          flame_total=sum(fv.values()), avoidable_total=avoid_total if d else None,
                          avoidable_kps=(avoid_total / k["duration_s"] / 1000.0) if d else None, stamina_known=bool(d)))
    return kills


def orders(db, ids):
    """The soak orders of the side's pulls: per order its states in order; the casts' landing rows; the movement
    owner refusals."""
    con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
    out = dict(orders=0, accepted=0, refused={}, unacknowledged=0, no_outcome=0, final={}, replaced=0, casts=[], refusals=[])
    for eid in ids:
        opened, ended = con.execute("select opened_ms, ended_ms from encounter where id=?", (eid,)).fetchone()
        players = {g for (g,) in con.execute("select guid from encounter_player where encounter=?", (eid,))}
        marks = ",".join("?" * len(players))
        # the pull's own rows: its players' orders (concurrent pulls share the time window)
        rows = con.execute(
            "select t, json_extract(payload,'$.order_id'), json_extract(payload,'$.state'), json_extract(payload,'$.reason'), "
            "json_extract(payload,'$.replaces'), json_extract(payload,'$.cast_id'), guid from event where subsystem='Group' and "
            "feature='controller' and type='order' and json_extract(payload,'$.kind')='soak' and t between ? and ? "
            f"and guid in ({marks}) order by id", (opened, ended + 10000, *players)).fetchall()
        by = {}
        cast_ids = set()
        for t, oid, state, reason, replaces, cast_id, _ in rows:
            by.setdefault(oid, []).append((state, reason, replaces))
            cast_ids.add(cast_id)
        for oid, states in by.items():
            names = [st for st, _, _ in states]
            if "issued" not in names:
                continue
            out["orders"] += 1
            if states[0][2]:
                out["replaced"] += 1
            if "accepted" in names:
                out["accepted"] += 1
            for st, reason, _ in states:
                if st == "refused":
                    out["refused"][reason] = out["refused"].get(reason, 0) + 1
            if "accepted" not in names and "refused" not in names:
                out["unacknowledged"] += 1
            last, reason, _ = states[-1]
            key = f"{last}{'{' + reason + '}' if reason else ''}"
            out["final"][key] = out["final"].get(key, 0) + 1
            if last in ("issued", "accepted", "fired"):
                out["no_outcome"] += 1
        for (p,) in con.execute("select payload from event where subsystem='Group' and feature='controller' and type='soak' "
                                "and t between ? and ?", (opened, ended + 10000)):
            d = json.loads(p)
            if d["cast_id"] not in cast_ids:
                continue
            d["encounter"] = eid
            out["casts"].append(d)
        for o, a, c, n in con.execute(
                "select json_extract(payload,'$.owner'), json_extract(payload,'$.asker'), json_extract(payload,'$.caller'), "
                "sum(json_extract(payload,'$.count')) from event where subsystem='Movement' and feature='owner' and type='refused' "
                f"and t between ? and ? and guid in ({marks}) group by 1,2,3", (opened, ended, *players)):
            out["refusals"].append(dict(encounter=eid, owner=o, asker=a, caller=c, count=n))
    return out


RANK = dict(liquid=13, breath=12, soak=11, intercept=10, arena=9, walk_out=8, hazard=7, tank_swap=6, kick=5, stand=4, assist=3,
            face_hold=3, run=2, follow=1)


def summarize(rows):
    def m(key):
        return med([r[key] for r in rows if r.get(key) is not None])
    hits = [h for r in rows for h in r["hits_per_cast"]]
    flamed = [h for r in rows for h in r["flamed_per_cast"]]
    return dict(n=len(rows), hits_per_cast=med(hits), hits_mean=statistics.mean(hits) if hits else float("nan"),
                flamed_per_cast=med(flamed), pyre_per_target=m("pyre_per_target"), pyre_pct=m("pyre_pct"),
                pyre_total=m("pyre_total"), flame_per_target=m("flame_per_target"), flame_pct=m("flame_pct"),
                flame_total=m("flame_total"), avoidable_kps=m("avoidable_kps"), duration_s=m("duration_s"),
                pyre_casts=m("pyre_casts"))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("db")
    ap.add_argument("sides", nargs="+")
    ap.add_argument("--ref-events", required=True)
    ap.add_argument("--ref-dir", required=True)
    ap.add_argument("--json")
    a = ap.parse_args()
    out = {"sides": {}}
    hps = None
    for side in a.sides:
        name, ids = side.split("=")
        pulls, ratio = ours(a.db, [int(x) for x in ids.split(",")])
        hps = hps or ratio
        out["sides"][name] = dict(pulls=pulls, summary=summarize(pulls), orders=orders(a.db, [int(x) for x in ids.split(",")]))
    out["hp_per_stamina"] = hps
    kills = reference(a.ref_events, a.ref_dir, hps)
    out["reference"] = dict(kills=kills, summary=summarize(kills))
    ref = out["reference"]["summary"]

    print(f"health per stamina (our victims, median max_hp / stamina): {hps:.2f}")
    print("\nper pull")
    print(f"{'side':10} {'pull':>4} {'result':6} {'dur_s':>6} {'deaths':>6} {'casts':>5} {'hits/cast':14} {'flamed/cast':14} "
          f"{'pyre/tgt':>9} {'pyre%hp':>7} {'pyre_tot':>9} {'flame/tgt':>9} {'flame%hp':>8} {'flame_tot':>9} {'avoid k/s':>9}")
    for name, s in out["sides"].items():
        for p in s["pulls"]:
            print(f"{name:10} {p['encounter']:>4} {p['result']:6} {p['duration_s']:6.1f} {p['deaths']:6} {p['pyre_casts']:5} "
                  f"{str(p['hits_per_cast']):14} {str(p['flamed_per_cast']):14} {p['pyre_per_target']:9.0f} {p['pyre_pct']:7.1f} "
                  f"{p['pyre_total']:9.0f} {p['flame_per_target']:9.0f} {p['flame_pct']:8.1f} {p['flame_total']:9.0f} {p['avoidable_kps']:9.1f}")
    for k in kills:
        av = f"{k['avoidable_kps']:9.1f}" if k["avoidable_kps"] is not None else f"{'-':>9}"
        print(f"{'reference':10} {k['kill'][:22]:>22} {k['duration_s']:6.1f} {k['pyre_casts']:5} {str(k['hits_per_cast']):14} "
              f"{str(k['flamed_per_cast']):14} {k['pyre_per_target']:9.0f} {k['pyre_pct']:7.1f} {k['pyre_total']:9.0f} "
              f"{k['flame_per_target']:9.0f} {k['flame_pct']:8.1f} {k['flame_total']:9.0f} {av}")

    print("\nmedians, and the ratio ours / reference (band 0.75-1.33)")
    keys = [("hits_per_cast", "pyre hits per cast"), ("flamed_per_cast", "flame targets per cast"),
            ("pyre_pct", "pyre % max health per target"), ("pyre_total", "pyre total per kill"),
            ("flame_pct", "flame % max health per target"), ("flame_total", "flame total per kill"),
            ("pyre_per_target", "pyre per target"), ("flame_per_target", "flame per target"),
            ("avoidable_kps", "avoidable damage k/s"), ("duration_s", "kill time s")]
    print(f"{'metric':32} {'reference':>12} " + " ".join(f"{n:>12} {'ratio':>6}" for n in out["sides"]))
    for key, label in keys:
        r = ref[key]
        line = f"{label:32} {r:12.1f} "
        for name, s in out["sides"].items():
            v = s["summary"][key]
            ratio = v / r if r else float("nan")
            flag = "" if key in ("avoidable_kps", "duration_s") else (" ok" if 0.75 <= ratio <= 1.33 else " OUT")
            line += f"{v:12.1f} {ratio:6.2f}{flag:4}"
        print(line)
    for name, s in out["sides"].items():
        o = s["orders"]
        print(f"\n{name}: soak orders {o['orders']} (accepted {o['accepted']}, refused {o['refused']}, unacknowledged "
              f"{o['unacknowledged']}, reassignments {o['replaced']}); final states {o['final']}; without an outcome {o['no_outcome']}")
        for c in o["casts"]:
            print(f"  pull {c['encounter']} cast {c['cast_id']}: planned {c['planned']} ordered {c['ordered']} landed {c['landed']} "
                  f"missed {c['missed']} unordered {c['unordered']} hits {c['hits']}")
        agg = {}
        for r in o["refusals"]:
            k = (r["owner"], r["asker"], r["caller"])
            agg[k] = agg.get(k, 0) + (r["count"] or 0)
        print(f"  Movement.owner.refused (owner rank > asker rank: ordered by the rank table):")
        for (ow, ak, ca), n in sorted(agg.items(), key=lambda kv: -kv[1]):
            ordered = RANK.get(ow, 0) > RANK.get(ak, 0)
            print(f"    {ow}({RANK.get(ow, '?')}) refused {ak}({RANK.get(ak, '?')}) at {ca}: {n}{'' if ordered else '  NOT ORDERED'}")
    if a.json:
        Path(a.json).write_text(json.dumps(out, indent=1, default=str))


if __name__ == "__main__":
    main()
