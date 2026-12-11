#!/usr/bin/env -S uv run --quiet --script
# /// script
# requires-python = ">=3.12"
# dependencies = ["click>=8.5,<9"]
# ///
"""Retail positions on Nek'zali the Soulcoiler (encounter 3470): the stored reference kill and the first N ranked kills,
read from Warcraft Logs events with includeResources (x, y of the unit the event's resources belong to, in 1/100 yd).

  retail-positions.py WCL_REF [--kills N] [--difficulty raid-finder] [--offline] [--json OUT]

Per kill:
  - the ranged damage dealers' and the healers' distance from the Soulcoil Well centre (their casts' positions);
  - how often they move: a move is two consecutive cast positions of one player more than 3 yd apart, per minute;
  - the Essence Rend (1287434) bearers' distance from the well at their last tick (where the Latent Cultist rises);
  - the players the Latent Cultist area (1288554) hits: their distance from the well (the cultist's path +- 6 yd);
  - the Latent Cultist burst (1292899) targets' distance from the well.
The well centre is Nek'zali's home in game coordinates; Warcraft Logs x/y are matched to it by the boss's own cast
positions (printed)."""
import importlib.machinery
import importlib.util
import json
import math
import statistics
import sys
from pathlib import Path

import click

WELL = (205.82, -0.18)
RANGED_SPECS = {"Mage-Arcane", "Mage-Fire", "Mage-Frost", "Warlock-Affliction", "Warlock-Demonology", "Warlock-Destruction",
                "Priest-Shadow", "Hunter-BeastMastery", "Hunter-Marksmanship", "Druid-Balance", "Shaman-Elemental",
                "Evoker-Devastation", "Evoker-Augmentation"}
AREA, REND, BURST = 1288554, 1287434, 1292899
BOSS = 259927


def load_wcl_ref(path):
    loader = importlib.machinery.SourceFileLoader("wcl_ref", str(path))
    spec = importlib.util.spec_from_loader("wcl_ref", loader)
    mod = importlib.util.module_from_spec(spec)
    sys.dont_write_bytecode = True
    loader.exec_module(mod)
    return mod


def q_res(code, fid, start, data_type, hostility, filt=None):
    after = "" if start is None else ", startTime: %s" % start
    f = ', filterExpression: "%s"' % filt if filt else ""
    return ('{ reportData { report(code: "%s") { events(dataType: %s, hostilityType: %s, fightIDs: [%d]%s%s, includeResources: true, '
            'limit: 10000) { data nextPageTimestamp } } } }' % (code, data_type, hostility, fid, after, f))


def q_npcs(code):
    return '{ reportData { report(code: "%s") { masterData { actors(type: "NPC") { id gameID name } } } } }' % code


def pct(vals, p):
    if not vals:
        return None
    s = sorted(vals)
    return s[min(len(s) - 1, int(round(p * (len(s) - 1))))]


def band(vals):
    if not vals:
        return "-"
    return "median %.1f, p10 %.1f, p90 %.1f, min %.1f, max %.1f (n %d)" % (statistics.median(vals), pct(vals, .1), pct(vals, .9),
                                                                         min(vals), max(vals), len(vals))


@click.command()
@click.argument("wcl_ref", type=click.Path(exists=True, dir_okay=False))
@click.option("--kills", type=int, default=10)
@click.option("--difficulty", default="raid-finder")
@click.option("--offline", is_flag=True)
@click.option("--json", "out_json", type=click.Path(dir_okay=False), default=None)
def main(wcl_ref, kills, difficulty, offline, out_json):
    W = load_wcl_ref(wcl_ref)
    w = W.make_client(None, 40, False, offline)
    _, diff, ref = W.stored_reference(3470, difficulty)
    found = [(ref["report"], ref["fight"], True)] + [(c, f, False) for c, f, _ in W.ranked_kills(w, 3470, diff, kills)
                                                    if (c, f) != (ref["report"], ref["fight"])]
    doc = []
    for code, fid, is_ref in found:
        fight = W.fight_of(w, code, fid)
        t0, t1 = fight["startTime"], fight["endTime"]
        units, _ = W.unit_names(w, code, fid)
        pd = W.report_of(w, W.q_details(code, fid))["playerDetails"]["data"]["playerDetails"]
        heal_ids = {p["id"] for p in pd.get("healers", [])}
        spec = {a: units[a].split("#")[0] for a in units}
        npcs = W.report_of(w, q_npcs(code))["masterData"]["actors"]
        boss_ids = {a["id"] for a in npcs if a["gameID"] == BOSS}
        casts = W.paged_events(w, lambda s: q_res(code, fid, s, "Casts", "Friendlies"))
        enemy = W.paged_events(w, lambda s: q_res(code, fid, s, "Casts", "Enemies"))
        mech = W.paged_events(w, lambda s: q_res(code, fid, s, "All", "Friendlies", "ability.id in (%d,%d,%d)" % (AREA, REND, BURST)))
        # the boss's positions (its own casts) give the axis match: the boss is tanked beside its home, the well
        bpos = [(e["x"] / 100, e["y"] / 100) for e in enemy if e.get("sourceID") in boss_ids and e.get("x") is not None]
        bx = statistics.median(p[0] for p in bpos) if bpos else None
        by = statistics.median(p[1] for p in bpos) if bpos else None
        # candidate maps of Warcraft Logs (x, y) to game (X, Y): pick the one that puts the boss nearest the well
        maps = {"X=x,Y=y": lambda x, y: (x, y), "X=y,Y=x": lambda x, y: (y, x), "X=-x,Y=-y": lambda x, y: (-x, -y),
                "X=-y,Y=-x": lambda x, y: (-y, -x), "X=x,Y=-y": lambda x, y: (x, -y), "X=-x,Y=y": lambda x, y: (-x, y),
                "X=y,Y=-x": lambda x, y: (y, -x), "X=-y,Y=x": lambda x, y: (-y, x)}
        best = min(maps, key=lambda k: math.dist(maps[k](bx, by), WELL)) if bpos else "X=x,Y=y"
        m = maps[best]

        def dist(e):
            X, Y = m(e["x"] / 100, e["y"] / 100)
            return math.dist((X, Y), WELL)

        def game(e):
            return m(e["x"] / 100, e["y"] / 100)
        # the resource unit of a Casts event is its source
        per = {}
        for e in sorted(casts, key=lambda e: e["timestamp"]):
            if e.get("x") is None or e["type"] != "cast" or e.get("sourceID") not in spec:
                continue
            per.setdefault(e["sourceID"], []).append((e["timestamp"], game(e)))
        ranged, healer = {}, {}
        for a, pts in per.items():
            role = "healer" if a in heal_ids else "ranged" if spec.get(a) in RANGED_SPECS else None
            if not role:
                continue
            d = [math.dist(p, WELL) for _, p in pts]
            moves = sum(1 for (_, p), (_, q) in zip(pts, pts[1:]) if math.dist(p, q) > 3.0)
            (healer if role == "healer" else ranged)[units[a]] = dict(dist_median=statistics.median(d), dist_p10=pct(d, .1),
                                                                     dist_p90=pct(d, .9), casts=len(pts),
                                                                     moves_per_min=moves / ((t1 - t0) / 60000))
        rend_last = {}
        for e in mech:
            if e.get("abilityGameID") == REND and e["type"] == "damage" and e.get("x") is not None:
                rend_last[(e.get("targetID"), e.get("tick") and 0)] = e
        rend_ticks = {}
        for e in sorted(mech, key=lambda e: e["timestamp"]):
            if e.get("abilityGameID") == REND and e["type"] == "damage" and e.get("x") is not None:
                rend_ticks.setdefault(e["targetID"], []).append(e)
        # one Essence Rend per bearer and application: split a bearer's ticks at gaps over 6 s
        rend_end = []
        for a, ts in rend_ticks.items():
            run = [ts[0]]
            for e in ts[1:]:
                if e["timestamp"] - run[-1]["timestamp"] > 6000:
                    rend_end.append(run[-1])
                    run = []
                run.append(e)
            rend_end.append(run[-1])
        area_hits = [dist(e) for e in mech if e.get("abilityGameID") == AREA and e["type"] == "damage" and e.get("x") is not None]
        burst_hits = [dist(e) for e in mech if e.get("abilityGameID") == BURST and e["type"] == "damage" and e.get("x") is not None]
        k = dict(report=code, fight=fid, reference=is_ref, duration_s=(t1 - t0) / 1000, axis=best,
                 boss_median_game=m(bx, by) if bpos else None, boss_from_well=math.dist(m(bx, by), WELL) if bpos else None,
                 ranged=ranged, healers=healer,
                 rend_end_from_well=[round(dist(e), 1) for e in rend_end],
                 rend_end_t=[round((e["timestamp"] - t0) / 1000, 1) for e in rend_end],
                 area_hit_from_well=[round(x, 1) for x in area_hits], burst_hit_from_well=[round(x, 1) for x in burst_hits])
        doc.append(k)
        rd = [v["dist_median"] for v in ranged.values()]
        hd = [v["dist_median"] for v in healer.values()]
        rm = [v["moves_per_min"] for v in ranged.values()]
        hm = [v["moves_per_min"] for v in healer.values()]
        print(f"== {code}#{fid}{' (reference)' if is_ref else ''}: {k['duration_s']:.1f} s, axis {best}, boss median "
              f"({k['boss_median_game'][0]:.1f}, {k['boss_median_game'][1]:.1f}) {k['boss_from_well']:.1f} yd from the well")
        print(f"  ranged ({len(rd)}) median distance per player: {band(rd)}; moves/min {band(rm)}")
        print(f"  healers ({len(hd)}) median distance per player: {band(hd)}; moves/min {band(hm)}")
        print(f"  Essence Rend last tick from the well: {band(k['rend_end_from_well'])}  {k['rend_end_from_well']}")
        print(f"  Latent Cultist area hits from the well: {band(area_hits)}")
        print(f"  Latent Cultist burst hits from the well: {band(burst_hits)}")
    pool = lambda key, role: [v[key] for k in doc for v in k[role].values()]
    print("== pooled over %d kills" % len(doc))
    print("  ranged distance: " + band(pool("dist_median", "ranged")))
    print("  ranged p10/p90 per player: p10 " + band(pool("dist_p10", "ranged")) + " | p90 " + band(pool("dist_p90", "ranged")))
    print("  ranged moves/min: " + band(pool("moves_per_min", "ranged")))
    print("  healer distance: " + band(pool("dist_median", "healers")))
    print("  healer p10/p90 per player: p10 " + band(pool("dist_p10", "healers")) + " | p90 " + band(pool("dist_p90", "healers")))
    print("  healer moves/min: " + band(pool("moves_per_min", "healers")))
    print("  Essence Rend last tick: " + band([x for k in doc for x in k["rend_end_from_well"]]))
    print("  Latent Cultist area hits: " + band([x for k in doc for x in k["area_hit_from_well"]]))
    print("  Latent Cultist burst hits: " + band([x for k in doc for x in k["burst_hit_from_well"]]))
    print(w.points_line(), file=sys.stderr)
    if out_json:
        Path(out_json).write_text(json.dumps(doc, indent=1))


if __name__ == "__main__":
    main()
