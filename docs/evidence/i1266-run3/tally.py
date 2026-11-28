#!/usr/bin/env python3
"""Item 1219 Den of Nalorakk (map 2825) run tally from a slice's bot event log (read-only).

One block per finder run (group + instance id, from Group.run.enter to Group.run.end): duration, deaths, wipes,
boss kills, the finder's finished-dungeon row, the bosses' Normal abilities seen hitting the party
(Combat.damage.taken by spell id), gate uses, and the cohesion numbers:
  * out-of-combat strung-out intervals (a Group.lead.regroup strung_out row with in_combat=false, to the next
    regroup shape row): seconds each, and whether a party member crossed a navigation link inside it
    (Travel.navlink.cross / use rows, or the anchor's own crossing that ended within 2 s before it);
  * regroup gave_up rows;
  * every Group.gate.use result=used: the shape row in force before it (must be gathered);
  * follower Movement.z.jump rows with |dz| > 20.
Usage: tally.py <bots-events.sqlite> [--since-ms T] [--json]
"""
import json
import sqlite3
import sys

BOSSES = {241812: "The Hoardmonger", 244100: "Sentinel of Winter", 246404: "Nalorakk"}
# Each boss's Normal abilities, by the spell ids that land on the party (the boss scripts' SPELL_* enums; the cast ids
# are bot_boss_event_cast's): an ability is seen when any of its ids is a Combat.damage.taken row's spell.
ABILITIES = {
    "Hoardmonger Ravenous Bellow": [1234681, 1235125],          # Hearty Bellow 1235125 is the empowered one
    "Hoardmonger Earthshatter Slam": [1234021, 1235129, 1235192],  # Bonespike Slam / Bonespike when empowered
    "Hoardmonger Spoiled Supplies": [1234233, 1234734, 1245593],   # throw 1234734, Putrid Burst 1245593
    "Sentinel Glacial Torment": [1235548, 1235549],
    "Sentinel Raging Squall": [1235623, 1235635, 1235641],
    "Sentinel Shattering Frostspike": [1235783, 1235795],
    "Sentinel Frozen Tempest": [1235656, 1297749],
    "Nalorakk Echoing Maul": [1242860, 1242887],
    "Nalorakk Fury of the War God": [1243002, 1243011, 1243408, 1255577],  # the Echoes' Echoing Fury / Spectral Slash
}
LIMIT_S = 10.0
MERGE_GAP_S = 3.0


def add_verdict(r):
    verdict = {
        "three_bosses": len(r["kills"]) == 3 or (len(r["kills"]) == 2 and r["finished_s"] is not None),
        "finished_dungeon": r["finished_s"] is not None,
        "abilities_all_seen": not r["abilities_missing"],
        "gave_up_0": not r["gave_up"],
        "gate_uses_after_gathered": r["gate_uses"] > 0 and not r["gate_uses_not_after_gathered"],
        "ooc_strung_out_back_in_10s": not r["strung_out_ooc_over_10s_no_crossing"],
        "zjumps_0": not r["zjumps_over_20"],
        "no_cave_door_cut_before_sentinel": "570512" not in r["door_cuts_before_sentinel"],
        "link12_5_of_5": len(r["link12_crossed_after_sentinel"]) == 5,
        "anchor_hop_after_gathered": r["anchor_link12_hop_after"] == "gathered",
        "path_rows_walked": "2" in r["path_waypoints"] and "3" in r["path_waypoints"],
        "cave_door_point_z_hub": r["cave_door_point_z"] is not None and abs(r["cave_door_point_z"] - 13.6) <= 3.0,
        "step_aside_on_mesh": not r["step_aside_off_mesh"],
        "run_ended_and_left": r["end"] is not None and r["left_instance"],
        "underworld_landing_near_floor": all(u["ok"] for u in r["underworld"]),
        "walk_through_water_door": r["tunnel_nearest_yd_after_hoardmonger"] is not None
            and r["tunnel_nearest_yd_after_hoardmonger"] <= 20.0,
    }
    r["verdict"] = verdict


def main(argv):
    db = argv[1]
    since = 0
    as_json = "--json" in argv
    until = 1 << 62
    if "--since-ms" in argv:
        since = int(argv[argv.index("--since-ms") + 1])
    if "--until-ms" in argv:
        until = int(argv[argv.index("--until-ms") + 1])
    con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
    con.row_factory = sqlite3.Row
    q = lambda sql, *a: con.execute(sql, a).fetchall()
    names = {r["guid"]: r["name"] for r in q("SELECT guid, name FROM bot")}

    enters = q("""SELECT e.t, e.guid, json_extract(e.payload,'$.group') g, json_extract(e.payload,'$.instance_id') i
                  FROM event e WHERE e.subsystem='Group' AND e.feature='run' AND e.type='enter' AND e.map=2825 AND e.t>=? AND e.t<=?
                  ORDER BY e.id""", since, until)
    runs = {}
    for r in enters:
        key = (r["g"], r["i"])
        run = runs.setdefault(key, {"start": r["t"], "members": set()})
        run["members"].add(r["guid"])
    ends = q("""SELECT e.t, e.payload FROM event e WHERE e.subsystem='Group' AND e.feature='run' AND e.type='end' AND e.t>=?
                ORDER BY e.id""", since)
    for r in ends:
        p = json.loads(r["payload"])
        key = (p.get("group"), p.get("instance_id"))
        if key in runs and "end" not in runs[key]:
            runs[key]["end"] = r["t"]
            runs[key]["end_row"] = p

    out = []
    for (group, inst), run in sorted(runs.items(), key=lambda kv: kv[1]["start"]):
        t0 = run["start"]
        t1 = run.get("end", 1 << 62)
        members = run["members"]
        mlist = ",".join(str(m) for m in members)
        rows = q(f"""SELECT e.id, e.t, e.guid, e.subsystem, e.feature, e.type, e.payload FROM event e
                     WHERE e.t BETWEEN ? AND ? AND e.guid IN ({mlist}) AND (
                        (e.subsystem='Group' AND e.feature IN ('lead','gate','pull','finder','wipe') )
                        OR (e.subsystem='Travel' AND e.feature='navlink' AND e.type IN ('cross','use'))
                        OR (e.subsystem='Movement' AND e.feature='z' AND e.type='jump' AND e.map=2825)
                        OR (e.subsystem='Combat' AND e.feature='death')
                        OR (e.subsystem='Combat' AND e.feature='damage' AND e.type='taken' AND e.map=2825
                            AND json_extract(e.payload,'$.spell') <> 0))
                     ORDER BY e.id""", t0, t1)
        res = {"group": group, "instance_id": inst, "members": sorted(names.get(m, str(m)) for m in members),
               "start_utc": t0, "end": run.get("end_row")}
        kills, finished, gate_uses, gave_up, zjumps, deaths = {}, None, [], [], [], 0
        abilities = {}
        shape = None          # (result, in_combat, t, id)
        intervals = []
        open_iv = None
        last_cross_t = {}
        crossings = []        # (t, guid)
        for r in rows:
            p = json.loads(r["payload"])
            k = (r["subsystem"], r["feature"], r["type"])
            if k == ("Travel", "navlink", "cross") or k == ("Travel", "navlink", "use"):
                crossings.append(r["t"])
                continue
            if k == ("Movement", "z", "jump"):
                if abs(p.get("dz", 0)) > 20:
                    zjumps.append((r["t"], names.get(r["guid"]), round(p["dz"], 1)))
                continue
            if r["subsystem"] == "Combat" and r["feature"] == "death":
                if True:
                    deaths += 1
                continue
            if k == ("Combat", "damage", "taken"):
                sp = p.get("spell")
                for ability, ids in ABILITIES.items():
                    if sp in ids:
                        abilities[ability] = abilities.get(ability, 0) + 1
                continue
            if k == ("Group", "pull", "kill") and p.get("entry") in BOSSES:
                kills.setdefault(BOSSES[p["entry"]], r["t"])
            elif k == ("Group", "finder", "queue") and p.get("lfg_state") == "finished-dungeon" and finished is None:
                finished = r["t"]
            elif k == ("Group", "gate", "use") and p.get("result") == "used":
                gate_uses.append({"t": r["t"], "user": names.get(r["guid"]), "use_entry": p.get("use_entry"),
                                  "after": shape[0] if shape else None,
                                  "after_in_combat": shape[1] if shape else None})
            elif k == ("Group", "lead", "regroup"):
                res_ = p.get("result")
                if res_ == "gave_up":
                    gave_up.append({"t": r["t"], "hold": p.get("hold"), "straggler": p.get("straggler"),
                                    "yd": p.get("straggler_yd")})
                if res_ in ("gathered", "strung_out"):
                    inc = bool(p.get("in_combat"))
                    if open_iv is not None:
                        open_iv["end"] = r["t"]
                        open_iv["seconds"] = (r["t"] - open_iv["start"]) / 1000.0
                        open_iv["crossing"] = any(open_iv["start"] - 2000 <= c <= r["t"] for c in crossings)
                        intervals.append(open_iv)
                        open_iv = None
                    if res_ == "strung_out" and not inc:
                        open_iv = {"start": r["t"], "straggler": p.get("straggler"),
                                   "yd": round(p.get("straggler_yd", 0), 1), "crossing_members": p.get("crossing")}
                    shape = (res_, inc, r["t"], r["id"])
        if open_iv is not None:
            open_iv["end"] = None
            open_iv["seconds"] = ((run.get("end") or rows[-1]["t"] if rows else t0) - open_iv["start"]) / 1000.0
            open_iv["crossing"] = any(c >= open_iv["start"] - 2000 for c in crossings)
            intervals.append(open_iv)
        # Item 1219: an offering's own interaction holds its user (the Salmon Pool spellclick casts Fishing 1239227, a
        # timed aura the user stands in): an interval whose straggler used a gate offering in the 30 s before it opened
        # is the offering's, not the party's spacing.
        for iv in intervals:
            iv["gate_use"] = any(g["user"] == iv.get("straggler") and 0 <= iv["start"] - g["t"] <= 30000 for g in gate_uses)
        bad = [iv for iv in intervals if iv["seconds"] > LIMIT_S and not iv["crossing"] and not iv["gate_use"]]
        # Item 1219: the Water Door 531150 (4241.7,-5284.2) behind The Hoardmonger. Before Sentinel of Winter dies:
        # Travel.door.cut rows on the Cave Door 570512 (the hub way) and on the Water Door, and the members' nearest
        # pass to the tunnel point beyond the door (4241,-5300).
        sentinel_t = kills.get("Sentinel of Winter", t1)
        hoard_t = kills.get("The Hoardmonger", t1)
        door_rows = q(f"""SELECT json_extract(e.payload,'$.door_entry') d, count(*) n FROM event e
                         WHERE e.t BETWEEN ? AND ? AND e.guid IN ({mlist}) AND e.subsystem='Travel' AND e.feature='door'
                         AND e.type='cut' GROUP BY 1""", t0, sentinel_t)
        tunnel = q(f"""SELECT min(min((e.x-4241)*(e.x-4241)+(e.y+5300)*(e.y+5300),
                          coalesce((json_extract(e.payload,'$.leg_x')-4241)*(json_extract(e.payload,'$.leg_x')-4241)
                                 + (json_extract(e.payload,'$.leg_y')+5300)*(json_extract(e.payload,'$.leg_y')+5300), 1e12))) d2
                      FROM event e WHERE e.t BETWEEN ? AND ? AND e.guid IN ({mlist}) AND e.map=2825""", hoard_t, sentinel_t)
        door_cuts = {str(r["d"]): r["n"] for r in door_rows}
        # Item 1219: the snow Ethereal Pyre (link 12, gameobject 616428) after Sentinel of Winter: members that crossed,
        # and the cohesion shape in force when the anchor's hop began (Travel.navlink.cross result=hop).
        link12 = q(f"""SELECT e.id, e.t, e.guid, json_extract(e.payload,'$.result') r FROM event e
                      WHERE e.t BETWEEN ? AND ? AND e.guid IN ({mlist}) AND e.subsystem='Travel' AND e.feature='navlink'
                      AND e.type='cross' AND json_extract(e.payload,'$.link')=12 ORDER BY e.id""", sentinel_t, t1)
        link12_crossed = sorted({names.get(r["guid"]) for r in link12 if r["r"] == "crossed"})
        anchor_hop_shape = None
        anchor = q(f"""SELECT e.guid FROM event e WHERE e.t BETWEEN ? AND ? AND e.guid IN ({mlist}) AND e.subsystem='Group'
                      AND e.feature='lead' AND e.type='regroup' LIMIT 1""", t0, t1)
        if anchor:
            hops = [r for r in link12 if r["r"] == "hop" and r["guid"] == anchor[0]["guid"]]
            if hops:
                before = q("""SELECT json_extract(payload,'$.result') r FROM event WHERE guid=? AND subsystem='Group'
                              AND feature='lead' AND type='regroup' AND json_extract(payload,'$.result') IN ('gathered','strung_out')
                              AND id < ? ORDER BY id DESC LIMIT 1""", anchor[0]["guid"], hops[0]["id"])
                anchor_hop_shape = before[0]["r"] if before else None
        # The guide's step path rows the run walked to (Guide.step.point_z with waypoint >= 0), per step.
        wp = q(f"""SELECT json_extract(e.payload,'$.step') npc, json_extract(e.payload,'$.waypoint') w,
                          round(json_extract(e.payload,'$.z'),1) z, json_extract(e.payload,'$.rule') rule FROM event e
                   WHERE e.t BETWEEN ? AND ? AND e.guid IN ({mlist}) AND e.subsystem='Guide' AND e.type='point_z'
                   AND json_extract(e.payload,'$.waypoint') >= 0 ORDER BY e.id""", t0, t1)
        waypoints = {}
        cave_door_z = None
        for r in wp:
            # the last resolution of each row: a row is resolved again when the bot's floor changes (run 5: the Cave
            # Door point at 61.7 from the snow arena, 13.5 once the anchor stood at the hub, before its walk began)
            waypoints.setdefault(str(r["npc"]), {})[r["w"]] = f"{r['z']}({r['rule']})"
            if str(r["npc"]) == "3" and r["w"] == 0:
                cave_door_z = r["z"]
        # Step-aside starts whose point is off the navmesh (offline check is the coordinator's; the row carries the point)
        sa = q(f"""SELECT e.guid, e.payload FROM event e WHERE e.t BETWEEN ? AND ? AND e.guid IN ({mlist})
                   AND e.subsystem='Combat' AND e.feature='spacing' AND e.type='step_aside'
                   AND json_extract(e.payload,'$.phase')='start'""", t0, t1)
        step_aside_off_mesh = [json.loads(r["payload"]) for r in sa if json.loads(r["payload"]).get("mesh_checked") is False]
        step_aside_starts = len(sa)
        unstick = q(f"""SELECT count(*) n FROM event e WHERE e.t BETWEEN ? AND ? AND e.guid IN ({mlist})
                       AND e.subsystem='Group' AND e.feature='follow' AND e.type='unstick'""", t0, t1)[0]["n"]
        # every member left the group and was seen off map 2825 within 120 s of the run's end
        left_group = q(f"""SELECT count(DISTINCT e.guid) n FROM event e WHERE e.t BETWEEN ? AND ? AND e.guid IN ({mlist})
                    AND e.subsystem='Group' AND e.feature='run' AND e.type='leave'
                    AND json_extract(e.payload,'$.result') IN ('left_group','left_run')""", t0, t1 + 5000)[0]["n"]
        off_map = q(f"""SELECT count(DISTINCT e.guid) n FROM event e WHERE e.t BETWEEN ? AND ? AND e.guid IN ({mlist})
                    AND e.map <> 2825""", t1, t1 + 120000)[0]["n"] if run.get("end") else 0
        left = min(left_group, off_map)
        # Underworld recoveries: the landing height against the nearest polygon's.
        uw = q(f"""SELECT e.t, e.guid, e.payload FROM event e WHERE e.t BETWEEN ? AND ? AND e.guid IN ({mlist})
                   AND e.subsystem='Travel' AND e.feature='underworld' AND e.type='recovered'""", t0, t1)
        underworld = []
        for r in uw:
            p_ = json.loads(r["payload"])
            to_z = float(p_["to"].split(",")[2])
            npz = p_.get("nearest_poly_z", -200000)
            underworld.append({"bot": names.get(r["guid"]), "method": p_.get("method"), "from": p_.get("from"), "to": p_.get("to"),
                               "nearest_poly_z": npz, "ok": npz > -100000 and abs(to_z - npz) <= 10.0})
        tunnel_yd = round(tunnel[0]["d2"] ** 0.5, 1) if tunnel and tunnel[0]["d2"] is not None else None
        # The shape flips at the radius while the anchor's walk creeps (held, then a step, then held): intervals
        # separated by less than MERGE_GAP_S of gathered time are one stretch of a member trailing at the radius.
        merged = []
        for iv in intervals:
            if merged and merged[-1]["end"] is not None and iv["start"] - merged[-1]["end"] < MERGE_GAP_S * 1000:
                m = merged[-1]
                m["end"] = iv["end"]
                m["seconds"] = ((iv["end"] or iv["start"]) - m["start"]) / 1000.0
                m["crossing"] = m["crossing"] or iv["crossing"]
                m["parts"] += 1
            else:
                merged.append({"start": iv["start"], "end": iv["end"], "seconds": iv["seconds"],
                               "crossing": iv["crossing"], "parts": 1})
        res.update({
            "kills": {n: (t - t0) / 1000.0 for n, t in kills.items()},
            "finished_s": (finished - t0) / 1000.0 if finished else None,
            "deaths_rows": deaths,
            "abilities": abilities,
            "abilities_missing": [a for a in ABILITIES if a not in abilities],
            "gate_uses": len(gate_uses),
            "gate_uses_not_after_gathered": [g for g in gate_uses if g["after"] != "gathered"],
            "gave_up": gave_up,
            "strung_out_ooc_intervals": len(intervals),
            "strung_out_ooc_seconds": round(sum(iv["seconds"] for iv in intervals), 1),
            "strung_out_ooc_over_10s_no_crossing": bad,
            "strung_out_ooc_gate_use": [round(iv["seconds"], 1) for iv in intervals if iv["seconds"] > LIMIT_S and iv["gate_use"]],
            "strung_out_ooc_worst_s": max([iv["seconds"] for iv in intervals], default=0.0),
            "trailing_stretches_over_10s": [{"start_utc_ms": m["start"], "seconds": round(m["seconds"], 1),
                                             "parts": m["parts"], "crossing": m["crossing"]}
                                            for m in merged if m["seconds"] > LIMIT_S],
            "zjumps_over_20": zjumps,
            "door_cuts_before_sentinel": door_cuts,
            "link12_crossed_after_sentinel": link12_crossed,
            "anchor_link12_hop_after": anchor_hop_shape,
            "path_waypoints": waypoints,
            "cave_door_point_z": cave_door_z,
            "underworld": underworld,
            "step_aside_starts": step_aside_starts,
            "step_aside_off_mesh": step_aside_off_mesh,
            "follow_unstick_rows": unstick,
            "left_instance": left == len(members),
            "tunnel_nearest_yd_after_hoardmonger": tunnel_yd,
        })
        out.append(res)

    for r in out:
        add_verdict(r)
    if as_json:
        print(json.dumps(out, indent=1, default=str))
        return 0
    for r in out:
        e = r["end"] or {}
        print(f"== {r['group']} instance {r['instance_id']}  members {' '.join(r['members'])}")
        print(f"   end: {e.get('ended_by')} done {e.get('done')}/{e.get('total')} seconds {e.get('seconds')} "
              f"deaths {e.get('deaths')} wipes {e.get('wipes')} pulls {e.get('pulls')}")
        print(f"   kills (s after enter): {r['kills']}   finished-dungeon at {r['finished_s']} s")
        print(f"   abilities hitting the party: {r['abilities']}  missing: {r['abilities_missing']}")
        print(f"   gate uses {r['gate_uses']}, not after a gathered row: {len(r['gate_uses_not_after_gathered'])} "
              f"{r['gate_uses_not_after_gathered']}")
        print(f"   regroup gave_up rows: {len(r['gave_up'])} {r['gave_up']}")
        print(f"   out-of-combat strung-out: {r['strung_out_ooc_intervals']} intervals, {r['strung_out_ooc_seconds']} s, "
              f"worst {r['strung_out_ooc_worst_s']} s; over {LIMIT_S:.0f} s without a crossing: "
              f"{len(r['strung_out_ooc_over_10s_no_crossing'])} {r['strung_out_ooc_over_10s_no_crossing']}; over {LIMIT_S:.0f} s while the straggler used an offering: "
              f"{r['strung_out_ooc_gate_use']}")
        print(f"   trailing stretches (strung-out intervals < {MERGE_GAP_S:.0f} s apart merged) over {LIMIT_S:.0f} s: "
              f"{len(r['trailing_stretches_over_10s'])} {r['trailing_stretches_over_10s']}")
        print(f"   Travel.door.cut before Sentinel of Winter by door entry: {r['door_cuts_before_sentinel']}; "
              f"nearest member row to the Water Door tunnel (4241,-5300) after The Hoardmonger: "
              f"{r['tunnel_nearest_yd_after_hoardmonger']} yd")
        print(f"   snow pyre (link 12) crossed after Sentinel of Winter: {len(r['link12_crossed_after_sentinel'])} "
              f"{r['link12_crossed_after_sentinel']}; the anchor's hop came after a {r['anchor_link12_hop_after']} row")
        print(f"   guide step path rows walked (guide step: waypoint -> z(rule)): {r['path_waypoints']}")
        print(f"   underworld recoveries: {r['underworld']}")
        print(f"   step_aside starts {r['step_aside_starts']} (without a navmesh check: {len(r['step_aside_off_mesh'])}); "
              f"Group.follow.unstick rows {r['follow_unstick_rows']}; Cave Door path point z {r['cave_door_point_z']}; "
              f"members out of the instance (Group.run.leave left_run) all: {r['left_instance']}")
        print(f"   Movement.z.jump |dz|>20: {len(r['zjumps_over_20'])} {r['zjumps_over_20']}")
        verdict = r["verdict"]
        print("   verdict: " + " ".join(f"{k}={'PASS' if v else 'FAIL'}" for k, v in verdict.items()))
    return 0 if out and all(all(r["verdict"].values()) for r in out) else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
