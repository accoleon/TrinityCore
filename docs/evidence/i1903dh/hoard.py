#!/usr/bin/env python3
"""The Hoardmonger at +24 per wave: pulls, kills, encounter durations, deaths by spell and per party, damage per hit
taken by ability, the boss's casts (Server.log `event ... result 0` lines) and the wipe recovery's death calls.

usage: hoard.py DB SERVER_LOG RUN_ID SINCE_MS UNTIL_MS
  DB          a bots-events sqlite (read-only)
  SERVER_LOG  the slice's Server.log (the boss lines carry its instance id); '-' to skip the cast table
  RUN_ID      the event run_id
  SINCE/UNTIL encounter.opened_ms window (epoch ms) of the wave
"""
import collections
import re
import sqlite3
import sys

HOARD = 3207
BOSS = 241812
NAMES = {0: "melee", 1234681: "Ravenous Bellow", 1235125: "Hearty Bellow", 1234734: "Spoiled Supplies",
         1245593: "Putrid Burst", 1234846: "Toxic Spores", 1234021: "Earthshatter Slam", 1235129: "Bonespike Slam",
         1235405: "Bonespiked"}


def party_of(name):
    return name[-2:]


def main():
    db, log, run_id, since, until = sys.argv[1], sys.argv[2], int(sys.argv[3]), int(sys.argv[4]), int(sys.argv[5])
    con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
    enc = con.execute("select id, instance_id, opened_ms, ended_ms, result from encounter where run_id=? and encounter_id=? "
                      "and opened_ms between ? and ? order by opened_ms", (run_id, HOARD, since, until)).fetchall()
    players = collections.defaultdict(dict)
    for e, guid, name in con.execute("select encounter, guid, name from encounter_player where encounter in (%s)"
                                     % ",".join(str(r[0]) for r in enc) or "0"):
        players[e][guid] = name
    parties = {e: party_of(next(iter(players[e].values()))) for e, *_ in enc if players[e]}

    print("## Pulls of The Hoardmonger (encounter, party, result, duration s, deaths, boss health at the end %)")
    hp = {}
    for e, tgt_max, end in con.execute("select encounter, max_health, health_end from encounter_target where entry=? and "
                                       "encounter in (%s)" % ",".join(str(r[0]) for r in enc), (BOSS,)):
        hp[e] = 100.0 * end / tgt_max if tgt_max else 0
    deaths = collections.defaultdict(list)
    for e, guid, t, spell in con.execute("select encounter, guid, t_ms, spell from encounter_death where encounter in (%s) "
                                         "order by t_ms" % ",".join(str(r[0]) for r in enc)):
        deaths[e].append((t, guid, spell))
    durations = []
    per_party = collections.Counter()
    for e, inst, opened, ended, result in enc:
        d = (ended - opened) / 1000
        durations.append(d)
        per_party[parties.get(e, "?")] += len(deaths[e])
        print(f"{e:4d} {parties.get(e, '?'):3s} inst {inst:4d} {result:5s} {d:7.1f} deaths {len(deaths[e]):3d} "
              f"boss {hp.get(e, 0):5.1f}%")
    kills = [(e, (en - o) / 1000) for e, _, o, en, r in enc if r == "kill"]
    print(f"\npulls {len(enc)}, kills {len(kills)} {kills}, wipes {sum(1 for r in enc if r[4] != 'kill')}")
    if durations:
        s = sorted(durations)
        print(f"duration median {s[len(s) // 2]:.1f} s, max {s[-1]:.1f} s; open > 300 s: {sum(1 for d in s if d > 300)}")

    print("\n## Deaths by spell (all pulls)")
    by_spell = collections.Counter(sp for e in deaths for _, _, sp in deaths[e])
    for sp, n in by_spell.most_common():
        print(f"  {sp:8d} {NAMES.get(sp, '?'):20s} {n}")
    print("\n## Deaths per party (all pulls)")
    for p, n in sorted(per_party.items()):
        print(f"  {p} {n}")

    print("\n## Damage taken from The Hoardmonger per hit (amount + absorbed), all pulls")
    rows = con.execute("select spell, sum(amount), sum(absorbed), sum(hits), max(max_hit) from encounter_spell where kind='taken' "
                       "and source_entry=? and encounter in (%s) group by spell" % ",".join(str(r[0]) for r in enc), (BOSS,)).fetchall()
    for sp, amt, ab, hits, mx in sorted(rows, key=lambda r: -(r[1] + r[2])):
        print(f"  {sp:8d} {NAMES.get(sp, '?'):20s} hits {hits:5d} per hit {(amt + ab) / max(hits, 1):10.0f} max {mx}")

    if log != "-":
        insts = {inst for _, inst, *_ in enc}
        casts = collections.Counter()
        first = collections.defaultdict(list)
        pat = re.compile(r"\[(\d+)\] The Hoardmonger \S+ instance (\d+): event (\S+(?: \S+)?) spell (\d+) result (\d+)")
        with open(log, errors="replace") as f:
            for line in f:
                m = pat.search(line)
                if m and int(m.group(2)) in insts and m.group(5) == "0":
                    casts[int(m.group(4))] += 1
        print("\n## Boss casts that started (Server.log, result 0)")
        for sp, n in casts.most_common():
            print(f"  {sp:8d} {n}")

    print("\n## Wipe recovery: death calls (Group.recovery call) in the window")
    for call, wipe, enc_flag, n in con.execute(
            "select json_extract(payload,'$.call'), json_extract(payload,'$.wipe'), json_extract(payload,'$.encounter'), count(*) "
            "from event where run_id=? and subsystem='Group' and feature='recovery' and type='call' and t between ? and ? "
            "group by 1,2,3 order by 4 desc", (run_id, since, until + 3600000)):
        print(f"  {call:20s} wipe {wipe} encounter {enc_flag}: {n}")


if __name__ == "__main__":
    main()
