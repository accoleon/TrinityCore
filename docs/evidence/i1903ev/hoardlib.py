"""Shared reader of The Hoardmonger's pulls in a bots-events database (read-only)."""
import collections
import json
import sqlite3

BOSS = 241812
ENCOUNTER = 3207
SPEC = {268: "Brew", 264: "Resto", 103: "Feral", 71: "Arms", 260: "Outlaw"}
NAME = {0: "Melee", 1234681: "Ravenous Bellow", 1235125: "Hearty Bellow", 1234734: "Spoiled Supplies", 1245593: "Putrid Burst",
        1234846: "Toxic Spores", 1234021: "Earthshatter Slam", 1235129: "Bonespike Slam", 1235405: "Bonespiked", 124255: "Stagger"}


def connect(spec):
    """DB[:RUN,RUN] to (connection, runs)."""
    path, _, runs = spec.partition(":")
    con = sqlite3.connect(f"file:{path}?mode=ro", uri=True)
    if runs:
        ids = [int(r) for r in runs.split(",")]
    else:
        ids = [r[0] for r in con.execute("select distinct run_id from encounter where encounter_id=?", (ENCOUNTER,))]
    return con, ids


def pulls(con, runs):
    """Every pull: dict with id, run, party, start, end, members {guid: spec}, deaths [(t s, guid, spell)], boss health at the end."""
    out = []
    marks = ",".join("?" * len(runs))
    for eid, run, start, end, result in con.execute(
            f"select id, run_id, opened_ms, ended_ms, result from encounter where encounter_id=? and run_id in ({marks}) order by opened_ms",
            (ENCOUNTER, *runs)).fetchall():
        rows = con.execute("select guid, name, spec from encounter_player where encounter=?", (eid,)).fetchall()
        hp = con.execute("select 100.0*health_end/max_health from encounter_target where encounter=? and entry=?", (eid, BOSS)).fetchone()
        out.append(dict(id=eid, run=run, start=start, end=end, result=result, party=rows[0][1][-2:] if rows else "?",
                        members={g: SPEC.get(s, str(s)) for g, _, s in rows}, names={n: g for g, n, _ in rows}, boss_end=hp[0] if hp else 0.0,
                        deaths=[(t / 1000 if t < 10**9 else (t - start) / 1000, g, s) for t, g, s in con.execute(
                            "select t_ms, guid, spell from encounter_death where encounter=? order by t_ms", (eid,))]))
    first = set()
    for p in out:
        p["first"] = (p["run"], p["party"]) not in first
        first.add((p["run"], p["party"]))
    return out


def rows(con, guid, start, end, kinds):
    """Events of one bot in [start, end] ms: (t, x, y, kind, payload) with kind 'Sub.feat.type'."""
    marks = " or ".join("(subsystem=? and feature=? and type=?)" for _ in kinds)
    args = [p for k in kinds for p in k.split(".")]
    return [(t, x, y, f"{s}.{f}.{ty}", json.loads(p)) for t, x, y, s, f, ty, p in con.execute(
        f"select t, x, y, subsystem, feature, type, payload from event where guid=? and t between ? and ? and ({marks}) order by t, id",
        (guid, int(start), int(end), *args))]


def ability(spell):
    return NAME.get(spell, str(spell))


def counter():
    return collections.Counter()
