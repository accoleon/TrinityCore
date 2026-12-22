#!/usr/bin/env python3
"""Every death in The Hoardmonger's pulls: the last 10 s by ability, health, position, own defensives, healer.

usage: deaths.py DB[:RUN,...] [--first] [--detail]
"""
import collections
import sys

import hoardlib as h

# Personal defensive: name, cooldown ms.
OWN = {"Brew": {115203: ("Fortifying Brew", 360000), 122783: ("Diffuse Magic", 90000), 1241059: ("Celestial Infusion", 45000)},
       "Resto": {108271: ("Astral Shift", 120000)}, "Feral": {61336: ("Survival Instincts", 180000), 22812: ("Barkskin", 60000)},
       "Arms": {118038: ("Die by the Sword", 120000), 97462: ("Rallying Cry", 180000), 202168: ("Impending Victory", 25000)},
       "Outlaw": {31224: ("Cloak of Shadows", 120000), 5277: ("Evasion", 120000), 1966: ("Feint", 15000), 185311: ("Crimson Vial", 30000)}}


def used_at(con, guid, spell, before, after):
    return [t for (t,) in con.execute("select t from event where guid=? and t between ? and ? and subsystem='Combat' and feature='cooldown' "
                                      "and type='cast' and json_extract(payload,'$.spell')=?", (guid, after, before, spell))]


def main():
    con, runs = h.connect(sys.argv[1])
    only_first, detail = "--first" in sys.argv, "--detail" in sys.argv
    tally, first_tally = collections.Counter(), collections.Counter()
    for p in h.pulls(con, runs):
        dead = {}
        for n, (at, guid, spell) in enumerate(p["deaths"]):
            t = p["start"] + at * 1000
            spec = p["members"].get(guid, "?")
            hits = h.rows(con, guid, t - 10000, t + 60, ["Combat.damage.taken"])
            by = collections.Counter()
            for _, _, _, _, d in hits:
                by[h.ability(d["spell"])] += d["health_removed"]
            (tally if n else first_tally)[h.ability(spell)] += 1
            if only_first and n:
                continue
            maxhp = hits[-1][4]["max_hp"] if hits else 1
            start_hp = (hits[0][4]["hp"] + hits[0][4]["health_removed"]) / maxhp if hits else 0
            ready = []
            for sid, (name, cd) in OWN.get(spec, {}).items():
                casts = used_at(con, guid, sid, t, t - cd)
                if not casts:
                    ready.append(name)
                elif t - casts[-1] < 10000:
                    ready.append(f"[{name} -{(t - casts[-1]) / 1000:.1f}s]")
            pots = [(r[4]["category"], round((t - r[0]) / 1000, 1)) for r in h.rows(con, guid, t - 10000, t + 60, ["Items.consumable.used"])]
            heal_dead = next((a for a, g, _ in p["deaths"] if p["members"].get(g) == "Resto" and a < at), None)
            got = sum(d["effective"] for (d,) in ((__import__("json").loads(x),) for (x,) in con.execute(
                "select payload from event where t between ? and ? and subsystem='Combat' and feature='heal' and type='done' and "
                "json_extract(payload,'$.target_guid')=?", (int(t - 10000), int(t), f"Player-1-{guid:08X}"))))
            boss = "" if not hits else f"({hits[-1][1]:.0f},{hits[-1][2]:.0f})"
            print(f"{p['run']} {p['party']} pull {p['id']} {'first' if p['first'] else 'again'} #{n + 1} {at:6.1f} s {spec:6s} by {h.ability(spell):17s} "
                  f"hp10 {start_hp:4.0%} lost " + ", ".join(f"{k} {v / maxhp:.0%}" for k, v in by.most_common()) +
                  f" | healed {got / maxhp:.0%} | healer {'dead' if heal_dead is not None else 'alive'} | ready {'; '.join(ready)} | pots {pots} {boss}")
            if detail:
                for tt, x, y, _, d in hits:
                    if d["outcome"] in ("dodge", "parry", "miss"):
                        continue
                    print(f"      {(tt - p['start']) / 1000:6.1f} {h.ability(d['spell']):17s} orig {d['original'] / 1000:6.0f}k taken {d['health_removed'] / 1000:6.0f}k "
                          f"abs {d['absorbed'] / 1000:5.0f}k over {d['overkill'] / 1000:5.0f}k hp after {d['hp'] / d['max_hp']:4.0%} ({x:.1f},{y:.1f})")
    print("\nkilling ability, first deaths:", first_tally.most_common())
    print("killing ability, later deaths:", tally.most_common())


if __name__ == "__main__":
    main()
