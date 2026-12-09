#!/usr/bin/env python3
"""Run 11 observables (run 10's, plus the creature-aura hazard episodes) per pull, read from a bots-events.sqlite (schema 5).

usage: observables.py <bots-events.sqlite> [encounter id ...]

Per pull:
- hazard: each bot's share of the pull with an open hazard episode (a `Combat.avoid.hazard` ground/front_arc line
  opens it, `clear` closes it; an episode open at the end counts to the end), median / max / bots over 15%;
  `hazard_escape` not_cast lines (5 s buckets per bot and spell) and the top hazard sources.
- casts: cast_verified lines of the cast-time spells Shadow Bolt 686, Lightning Bolt 188196, Healing Wave 77472,
  Holy Light 82326, Frostbolt 116, Chain Heal 1064.
- melee: spell 0 `Combat.damage.done` hits per minute per player on the boss creatures (Zul'jan 257911,
  Ula'tek 268956, Gore Rattle 259555).
- posture: dps_spot / dps_spot_none lines per reason, victim_height range per victim.
"""
import json
import sqlite3
import statistics
import sys

CAST_TIME = {686: "Shadow Bolt", 188196: "Lightning Bolt", 77472: "Healing Wave", 82326: "Holy Light", 116: "Frostbolt",
             1064: "Chain Heal"}
BOSSES = {257911: "Zul'jan", 268956: "Ula'tek", 259555: "Gore Rattle"}


def main(argv):
    if len(argv) < 2:
        print(__doc__)
        return 2
    db = sqlite3.connect(f"file:{argv[1]}?mode=ro", uri=True)
    wanted = {int(a) for a in argv[2:]}
    for enc, eid, name, start, end, result in db.execute(
            "SELECT id, encounter_id, name, opened_ms, ended_ms, result FROM encounter ORDER BY id").fetchall():
        if wanted and enc not in wanted:
            continue
        secs = (end - start) / 1000
        print(f"== pull {enc} {name} ({eid}) {result} {secs:.1f} s")
        players = db.execute("SELECT guid, name, role FROM encounter_player WHERE encounter=?", (enc,)).fetchall()
        shares = []
        for guid, pname, role in players:
            rows = db.execute("SELECT t, json_extract(payload,'$.what') FROM event WHERE guid=? AND feature='avoid' AND type='hazard'"
                              " AND t BETWEEN ? AND ? ORDER BY t", (guid, start, end)).fetchall()
            active = None
            total = 0
            for t, what in rows:
                if what in ("ground", "front_arc") and active is None:
                    active = t
                elif what == "clear" and active is not None:
                    total += t - active
                    active = None
            if active is not None:
                total += end - active
            shares.append((total / (end - start), pname))
        vals = [s for s, _ in shares]
        over = sorted([(s, n) for s, n in shares if s > 0.15], reverse=True)
        print(f"   hazard open share: median {statistics.median(vals) * 100:.1f}%  max {max(vals) * 100:.1f}%  bots >15%: {len(over)}"
              + ("  (" + ", ".join(f"{n} {s * 100:.0f}%" for s, n in over[:8]) + ")" if over else ""))
        srcs = db.execute("SELECT json_extract(payload,'$.source'), json_extract(payload,'$.spell'), count(*) FROM event"
                          " WHERE feature='avoid' AND type='hazard' AND json_extract(payload,'$.what') IN ('ground','front_arc')"
                          " AND t BETWEEN ? AND ? GROUP BY 1,2 ORDER BY 3 DESC LIMIT 5", (start, end)).fetchall()
        print("   hazard episodes by source: " + "; ".join(f"{s}/{sp} {c}" for s, sp, c in srcs))
        auras = db.execute("SELECT json_extract(payload,'$.source'), json_extract(payload,'$.aura_spell_id'),"
                           " json_extract(payload,'$.aura_trigger_spell_id'), json_extract(payload,'$.radius'), count(*) FROM event"
                           " WHERE feature='avoid' AND type='hazard' AND json_extract(payload,'$.what')='ground'"
                           " AND json_extract(payload,'$.spell_id')=0 AND json_extract(payload,'$.trigger_spell_id')=0"
                           " AND json_extract(payload,'$.reach_entry')=0 AND t BETWEEN ? AND ? GROUP BY 1,2,3,4 ORDER BY 5 DESC",
                           (start, end)).fetchall()
        print("   creature-aura hazard episodes (spell 0): " + ("; ".join(f"{s} aura {a} -> {tr} r={r:g} x{c}" for s, a, tr, r, c in auras)
                                                               if auras else "none"))
        gates = db.execute("SELECT json_extract(payload,'$.gate'), count(*) FROM event WHERE feature='rotation' AND type='cast'"
                           " AND json_extract(payload,'$.what')='not_cast' AND t BETWEEN ? AND ? GROUP BY 1 ORDER BY 2 DESC",
                           (start, end)).fetchall()
        print("   not_cast lines by gate: " + ", ".join(f"{g} {c}" for g, c in gates))
        casts = dict(db.execute("SELECT json_extract(payload,'$.spell'), count(*) FROM event WHERE feature='rotation'"
                                " AND type='cast_verified' AND t BETWEEN ? AND ? AND json_extract(payload,'$.spell') IN (%s)"
                                " GROUP BY 1" % ",".join(map(str, CAST_TIME)), (start, end)).fetchall())
        print("   cast-time casts verified: " + ", ".join(f"{CAST_TIME[s]} {casts.get(s, 0)}" for s in CAST_TIME))
        melee = db.execute("SELECT e.guid, json_extract(e.payload,'$.target_entry'), count(*) FROM event e WHERE e.feature='damage'"
                           " AND e.type='done' AND json_extract(e.payload,'$.spell')=0 AND json_extract(e.payload,'$.source') IS NULL"
                           " AND e.t BETWEEN ? AND ? AND json_extract(e.payload,'$.target_entry') IN (%s) GROUP BY 1,2"
                           % ",".join(map(str, BOSSES)), (start, end)).fetchall()
        names = {g: n for g, n, _ in players}
        by_boss = {}
        for guid, entry, count in melee:
            by_boss.setdefault(entry, []).append((count / secs * 60, names.get(guid, str(guid))))
        for entry in BOSSES:
            rows = sorted(by_boss.get(entry, []), reverse=True)
            if rows:
                print(f"   spell 0 hits/min on {BOSSES[entry]}: " + ", ".join(f"{n} {r:.1f}" for r, n in rows))
            else:
                print(f"   spell 0 hits/min on {BOSSES[entry]}: none")
        posture = db.execute("SELECT json_extract(payload,'$.what'), json_extract(payload,'$.reason'), count(*) FROM event"
                             " WHERE feature='spacing' AND type='posture' AND json_extract(payload,'$.what') LIKE 'dps_spot%'"
                             " AND t BETWEEN ? AND ? GROUP BY 1,2", (start, end)).fetchall()
        print("   dps posture lines: " + ", ".join(f"{w}/{r} {c}" for w, r, c in posture))
        heights = db.execute("SELECT json_extract(payload,'$.victim'), min(json_extract(payload,'$.victim_height')),"
                             " max(json_extract(payload,'$.victim_height')), sum(json_extract(payload,'$.passed') > 0), count(*)"
                             " FROM event WHERE feature='spacing' AND type='posture' AND json_extract(payload,'$.victim_height') IS NOT NULL"
                             " AND t BETWEEN ? AND ? GROUP BY 1",
                             (start, end)).fetchall()
        for victim, lo, hi, passed, count in heights:
            print(f"   posture victim {victim}: victim_height {lo:.2f}..{hi:.2f}, lines with passed>0 {passed}/{count}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
