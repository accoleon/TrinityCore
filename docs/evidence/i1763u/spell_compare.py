#!/usr/bin/env python3
"""Nek'zali raid finder, Warrior Fury and Demon Hunter Devourer: per spell on Nek'zali over the whole kill, retail against
ours - hits per kill per player, average hit, crit-free median hit - and casts per minute of the spec's buttons.

Retail: the reference kill Qd8PDF6ZC7MtLWXG fight 22 (boss_dmg.json of run T's archived Warcraft Logs responses), specs
from the reference .json, pets folded into their owner. Ours: a slice's bots-events.sqlite, Combat/damage/done on
Nek'zali (non-periodic) and Combat/rotation/cast_verified|cast_unverified, specs from encounter_player.
usage: spell_compare.py RETAIL_DIR REF_JSON SQLITE:ENC[,ENC...] [SQLITE:ENC ...]"""
import collections, json, sqlite3, statistics, sys

BOSS = 259927
SPECS = {(1, 72): "Warrior-Fury", (12, 1480): "DemonHunter-Devourer"}
HIT_SPELLS = {"Warrior-Fury": [23881, 335096, 280849, 163558, 446005, 184707, 184709, 201363, 201364, 85384, 96103, 50622, 95738],
              "DemonHunter-Devourer": [1214595, 1213649]}
CAST_SPELLS = {"Warrior-Fury": [23881, 85288, 184367, 1719, 280735],
               "DemonHunter-Devourer": [473728, 1217605, 1221150, 1225826, 1217610]}


def retail(rdir, ref):
    meta = json.load(open(f"{rdir}/meta.json"))
    owner = {a["id"]: a["petOwner"] for a in meta["masterData"]["actors"] if a.get("petOwner")}
    spec = {p["actor_id"]: p["spec"] for p in json.load(open(ref))["players"]}
    ev = json.load(open(f"{rdir}/boss_dmg.json"))["events"]
    hits = collections.defaultdict(list)
    for e in ev:
        if e["type"] == "damage" and e.get("tick") is None and e.get("amount", 0) > 0:
            s = spec.get(owner.get(e["sourceID"], e["sourceID"]))
            if s in HIT_SPELLS:
                hits[(s, e["abilityGameID"])].append((e["amount"], e.get("hitType") == 2))
    length = max(e["t_s"] for e in ev)
    players = collections.Counter(spec.values())
    return hits, {s: players[s] for s in HIT_SPELLS}, length


def ours(path, encs):
    db = sqlite3.connect(f"file:{path}?immutable=1", uri=True)
    hits, casts, nplayers, kills, minutes = collections.defaultdict(list), collections.Counter(), collections.Counter(), 0, collections.Counter()
    for enc in encs:
        t0, t1 = db.execute("select opened_ms, ended_ms from encounter where id=?", (enc,)).fetchone()
        sp = {}
        for g, c, s in db.execute("select guid, class, spec from encounter_player where encounter=?", (enc,)):
            if (c, s) in SPECS:
                sp[g] = SPECS[(c, s)]
                nplayers[sp[g]] += 1
                minutes[sp[g]] += (t1 - t0) / 60000
        kills += 1
        q = ("select guid, feature, type, payload from event where subsystem='Combat' and t between ? and ? and "
             "((feature='damage' and type='done') or (feature='rotation' and type in ('cast_verified','cast_unverified')))")
        for g, f, ty, p in db.execute(q, (t0, t1)):
            if g not in sp:
                continue
            p = json.loads(p)
            if f == "damage":
                if p.get("target_entry") == BOSS and p.get("kind") != "periodic":
                    hits[(sp[g], p.get("spell", 0))].append((p["amount"], None))
            else:
                casts[(sp[g], int(p.get("spell", 0)))] += 1
    return hits, casts, nplayers, minutes


def main():
    rdir, ref = sys.argv[1:3]
    rh, rplayers, rlen = retail(rdir, ref)
    print(f"retail: reference kill {rlen:.1f} s, players per spec {rplayers}")
    for arg in sys.argv[3:]:
        path, encs = arg.rsplit(":", 1)
        encs = [int(e) for e in encs.split(",")]
        oh, oc, on, om = ours(path, encs)
        print(f"\nours: {path} encounters {encs}; player-kills per spec {dict(on)}")
        for spec in HIT_SPELLS:
            print(f"\n{spec}: per player and kill on Nek'zali (retail {rplayers[spec]} players, ours {on[spec]} player-kills)")
            print(f"{'spell':>8} {'r hits':>7} {'o hits':>7} {'r avg':>8} {'o avg':>8} {'ratio':>6} {'r nc med':>9} {'o med':>8} {'r dmg M':>8} {'o dmg M':>8}")
            for s in HIT_SPELLS[spec]:
                r, o = rh.get((spec, s), []), oh.get((spec, s), [])
                if not r and not o:
                    continue
                rn, onn = len(r) / max(rplayers[spec], 1), len(o) / max(on[spec], 1)
                ra = statistics.mean(a for a, _ in r) if r else 0
                oa = statistics.mean(a for a, _ in o) if o else 0
                rnc = statistics.median([a for a, c in r if not c]) if any(not c for _, c in r) else 0
                om_ = statistics.median(a for a, _ in o) if o else 0
                print(f"{s:8d} {rn:7.1f} {onn:7.1f} {ra:8.0f} {oa:8.0f} {oa / ra if ra else 0:6.2f} {rnc:9.0f} {om_:8.0f} "
                      f"{ra * rn / 1e6:8.2f} {oa * onn / 1e6:8.2f}")
            print(f"  casts per minute (ours, per player): " + ", ".join(
                f"{s} {oc[(spec, s)] / om[spec]:.2f}" for s in CAST_SPELLS[spec] if om[spec]))


main()
