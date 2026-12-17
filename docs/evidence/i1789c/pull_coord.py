#!/usr/bin/env python3
"""Pull coordination per boss pull of a slice's event log (item 1789).

usage: pull_coord.py <bots-events.sqlite> [--since-ms T] [--suffixes abcde]

Per encounter (Nek'zali 3470, The Twin Fangs 3421) of each raid (bots named with a one-letter suffix):
  prepull   the run's `Group.pull.prepull` rows before the pull (started / pull / aborted) and the hold's seconds
  openers   each damage dealer's and tank's first damage on the boss (the encounter's targets of at least half the top
            maximum health) from the pull, seconds (at the pull: <= 2.5 s)
  lust      raid haste casts (Time Warp 80353, Bloodlust 2825, Heroism 32182) in the encounter and on trash
  ready     of the (member, major cooldown) pairs the member casts at all in its run, the share not cast in the
            cooldown before the pull (each spell's cooldown from SpellCooldowns)
  dmg20     the raid's damage (Combat.damage.done amount, pets included) in the first 20 s from the pull
  kill_s, deaths (encounter_death), result
Casts are read from the rotation's cast rows (Combat.rotation cast_verified / cast_unverified, and Combat.cooldown cast
when the binary writes it).
"""
import json
import sqlite3
import statistics
import sys
from collections import defaultdict

LUST = {80353, 2825, 32182, 390386, 264667}
# Major cooldowns of the wing 3316 roster's rotations (the rows gated by boss_reserve) and the raid haste spells, with
# their cooldowns (SpellCooldowns RecoveryTime / CategoryRecoveryTime; Celestial Alignment's record reads 1 s, taken as
# 180 s).
MAJOR_MS = {
    12472: 120000, 365350: 90000, 190319: 120000, 194223: 180000, 102558: 180000, 50334: 180000, 49028: 120000,
    10060: 120000, 228260: 120000, 31884: 120000, 1719: 90000, 107574: 90000, 227847: 90000, 391528: 120000,
    384352: 60000, 114050: 180000, 80353: 300000, 2825: 300000, 32182: 300000,
}
NAMES = {3470: "Nek'zali", 3421: "Twin Fangs"}


def main():
    path = sys.argv[1]
    since = 0
    suffixes = None
    args = sys.argv[2:]
    for i, a in enumerate(args):
        if a == "--since-ms":
            since = int(args[i + 1])
        if a == "--suffixes":
            # one-letter suffixes run together ("abcde"), longer ones comma-separated ("ga,gb")
            suffixes = set(args[i + 1].split(",")) if "," in args[i + 1] else set(args[i + 1])
    db = sqlite3.connect(f"file:{path}?mode=ro", uri=True)
    encs = db.execute(
        "select id, encounter_id, instance_id, opened_ms, ended_ms, result from encounter where encounter_id in (3470,3421)"
        " and opened_ms >= ? order by opened_ms", (since,)).fetchall()
    rows = []
    for eid, enc, inst, opened, ended, result in encs:
        players = db.execute("select guid, name, role, spec from encounter_player where encounter=?", (eid,)).fetchall()
        if not players:
            continue
        suffix = players[0][1][-1]
        if suffixes and not any(players[0][1].endswith(x) for x in suffixes):
            continue
        if suffixes:
            suffix = next(x for x in suffixes if players[0][1].endswith(x))
        guids = {p[0] for p in players}
        gl = ",".join(str(g) for g in guids)
        # casts of the raid's members over the whole run (this instance's map time; the run is the raid's)
        casts = defaultdict(list)  # (guid, spell) -> [t]
        for g, t, payload, typ, feat in db.execute(
                f"select guid, t, payload, type, feature from event where guid in ({gl}) and subsystem='Combat' and "
                "((feature='rotation' and type in ('cast_verified','cast_unverified')) or (feature='cooldown' and type='cast'))"):
            sp = json.loads(payload).get("spell")
            if sp in MAJOR_MS or sp in LUST:
                casts[(g, sp)].append(t)
        # one cast can carry both a cooldown cast row and its cast_verified row (read up to 2 s later): merge casts within 3 s
        for k, ts in casts.items():
            ts.sort()
            merged = []
            for t in ts:
                if not merged or t - merged[-1] > 3000:
                    merged.append(t)
            casts[k] = merged
        # this raid's encounter windows (to tell trash from boss)
        windows = [(o, e) for (_i, _en, ins, o, e, _r) in encs if ins == inst]

        # A cast at the boss can come up to a second before the encounter's opening is recorded (the boss is attacked
        # in the tick before the encounter state changes): a boss window starts 1 s before the opening.
        def in_boss(t):
            return any(o - 1000 <= t <= e for o, e in windows)

        lust_boss = sum(1 for (g, sp), ts in casts.items() if sp in LUST for t in ts if opened - 1000 <= t <= ended)
        lust_trash = sum(1 for (g, sp), ts in casts.items() if sp in LUST for t in ts if not in_boss(t))
        pairs = [(g, sp) for (g, sp) in casts if sp in MAJOR_MS and sp not in LUST]
        spent = [(g, sp) for (g, sp) in pairs if any(opened - MAJOR_MS[sp] <= t < opened for t in casts[(g, sp)])]
        ready = len(pairs) - len(spent)
        if "--detail" in args:
            names = {p[0]: p[1] for p in players}
            for g, sp in spent:
                last = max(t for t in casts[(g, sp)] if t < opened)
                print(f"# {NAMES.get(enc, enc)} {suffix}: {names.get(g, g)} spell {sp} cast {(opened - last) / 1000.0:.1f} s before the pull")
        # openers: first damage of each damage dealer / tank from the pull
        targets = db.execute("select entry, max_health from encounter_target where encounter=?", (eid,)).fetchall()
        top = max((h for _e, h in targets), default=0)
        bosses = ",".join(str(e) for e in {e for e, h in targets if h >= top * 0.5}) or "0"
        first = {}
        for g, t in db.execute(
                f"select guid, min(t) from event where guid in ({gl}) and subsystem='Combat' and feature='damage' and type='done'"
                f" and json_extract(payload,'$.target_entry') in ({bosses}) and t >= ? and t <= ? group by guid",
                (opened - 1500, opened + 30000)):
            first[g] = (t - opened) / 1000.0
        dd = [p for p in players if p[2] in ("dps", "damage", "tank", "DAMAGER", "TANK")]
        if not dd:
            dd = [p for p in players if (p[2] or "").lower() != "healer"]
        offsets = [first.get(p[0]) for p in dd]
        at_pull = sum(1 for o in offsets if o is not None and o <= 2.5)
        dmg20 = db.execute(
            f"select coalesce(sum(json_extract(payload,'$.amount')),0) from event where guid in ({gl}) and subsystem='Combat' and"
            " feature='damage' and type='done' and t >= ? and t < ?", (opened, opened + 20000)).fetchone()[0]
        deaths = db.execute("select count(*) from encounter_death where encounter=?", (eid,)).fetchone()[0]
        pre = db.execute(
            "select t, json_extract(payload,'$.result'), json_extract(payload,'$.seconds') from event where subsystem='Group'"
            " and feature='pull' and type='prepull' and json_extract(payload,'$.instance_id')=? and t between ? and ?"
            " order by t", (inst, opened - 60000, opened + 1000)).fetchall()
        pre_result = ",".join(r[1] for r in pre) or "-"
        hold = next((r[2] for r in pre if r[1] == "pull"), None)
        rows.append(dict(suffix=suffix, enc=NAMES.get(enc, enc), id=eid, result=result, kill_s=(ended - opened) / 1000.0,
                         prepull=pre_result, hold_s=hold, openers=f"{at_pull}/{len(dd)}",
                         opener_share=at_pull / len(dd) if dd else 0,
                         opener_median=statistics.median([o for o in offsets if o is not None]) if any(o is not None for o in offsets) else None,
                         lust_boss=lust_boss, lust_trash=lust_trash, ready=f"{ready}/{len(pairs)}",
                         ready_share=ready / len(pairs) if pairs else 1.0, dmg20_m=dmg20 / 1e6, deaths=deaths))
    hdr = ["suffix", "enc", "id", "result", "kill_s", "prepull", "hold_s", "openers", "opener_median", "lust_boss",
           "lust_trash", "ready", "dmg20_m", "deaths"]
    print("\t".join(hdr))
    for r in rows:
        print("\t".join("" if r[h] is None else (f"{r[h]:.1f}" if isinstance(r[h], float) else str(r[h])) for h in hdr))
    for enc in sorted({r["enc"] for r in rows}):
        rs = [r for r in rows if r["enc"] == enc]
        print(f"# {enc}: n={len(rs)} kill median {statistics.median(r['kill_s'] for r in rs):.1f} worst {max(r['kill_s'] for r in rs):.1f}"
              f" | dmg20 median {statistics.median(r['dmg20_m'] for r in rs):.1f}M worst {min(r['dmg20_m'] for r in rs):.1f}M"
              f" | opener share {sum(r['opener_share'] for r in rs) / len(rs):.2f} | ready share {sum(r['ready_share'] for r in rs) / len(rs):.2f}"
              f" | lust trash {sum(r['lust_trash'] for r in rs)} boss {sum(r['lust_boss'] for r in rs)} | deaths {sum(r['deaths'] for r in rs)}")


if __name__ == "__main__":
    main()
