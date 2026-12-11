#!/usr/bin/env python3
"""Per-hit decomposition of the boss's melee swings on the tanks: ours against the reference kill.

usage: perhit.py <slice> <encounter id> [<ref events json>]

Ours: the slice's Combat.damage.taken rows (kind melee, source Nek'zali the Soulcoiler) of every tank inside the
encounter window. `taken` = damage + absorbed (Warcraft Logs' amount + absorbed); `pre` = the swing after the
victim's damage-taken modifiers and before armor (original + clean on a normal hit; original + clean - blocked on a
block), present when the row carries `clean`.
Reference: wcl-ref events 3470 --difficulty raid-finder --ability 1 --type damage --limit 0 --json: amount,
absorbed, unmitigatedAmount (the swing before every mitigation). A row without unmitigatedAmount is an avoided swing.
"""
import collections
import json
import sqlite3
import statistics
import sys

ROOT = "/home/accoleon/wowmidnight"
BOSS = "Nek'zali the Soulcoiler"
TANKS = {"Hornarbris": "Warrior-Protection", "Vorgufen": "Druid-Guardian"}


def med(v):
    return statistics.median(v) if v else 0


def ours(slice_name, encounter):
    db = sqlite3.connect(f"file:{ROOT}/stacks/active/{slice_name}/logs/worldserver/bots-events.sqlite?mode=ro", uri=True)
    start, end = db.execute("select opened_ms, ended_ms from encounter where id=?", (encounter,)).fetchone()
    out = {}
    for name, spec in TANKS.items():
        row = db.execute("select guid, name from bot where name like ?", (name + "%",)).fetchall()
        rows = []
        for guid, full in row:
            rows += [json.loads(p) for (p,) in db.execute(
                "select payload from event where subsystem='Combat' and feature='damage' and type='taken' and guid=? and t between ? and ?",
                (guid, start, end))]
        out[spec] = [r for r in rows if r.get("kind") == "melee" and r.get("source") == BOSS]
    return out


def report_ours(spec, rows):
    n = len(rows)
    oc = collections.Counter(r["outcome"] for r in rows)
    hits = [r for r in rows if r["outcome"] not in ("parry", "dodge", "miss", "evade", "immune")]
    taken = [r["damage"] + r["absorbed"] for r in hits]
    absorbs = collections.Counter()
    for r in hits:
        for part in filter(None, r.get("absorbs", "").split(",")):
            sid, amt = part.split(":")
            absorbs[sid] += int(amt)
    print(f"== ours {spec}: {n} swings  outcomes {dict(oc)}")
    if not hits:
        return
    print(f"  per landed hit: taken(amount+absorbed) median {med(taken):.0f} mean {statistics.mean(taken):.0f};"
          f" amount mean {statistics.mean(r['damage'] for r in hits):.0f}; per swing (avoided as 0) {sum(taken)/n:.0f}")
    blocks = [r for r in hits if r["outcome"] == "block"]
    if blocks:
        share = [r["blocked"] / r["original"] for r in blocks if r["original"]]
        print(f"  blocks {len(blocks)}/{len(hits)} landed; blocked share of the after-armor hit median {med(share):.3f}"
              f" (min {min(share):.3f} max {max(share):.3f})")
    print(f"  absorbed total {sum(r['absorbed'] for r in hits)} by source {dict(absorbs)}")
    with_pre = [r for r in hits if "clean" in r]
    if with_pre:
        pre, arm = [], []
        for r in with_pre:
            if r["outcome"] == "block":
                p = r["original"] + r["clean"] - r["blocked"]
            elif r["outcome"] == "crit":
                p = None
            else:
                p = r["original"] + r["clean"]
            if p:
                pre.append(p)
                arm.append(r["original"] / p if r["outcome"] != "block" else r["original"] / p)
        armors = [r["armor"] for r in with_pre]
        print(f"  pre-armor swing median {med(pre):.0f}; armor value median {med(armors):.0f};"
              f" after-armor / pre-armor median {med(arm):.3f} (armor reduction {1-med(arm):.3f})")
        print(f"  versatility DR median {med([r['vers_dr'] for r in with_pre]):.2f}%;"
              f" damage-taken auras {collections.Counter(r['taken_auras'] for r in with_pre).most_common(6)}")
        nocrit = [r for r in with_pre if r["outcome"] != "crit"]
        ratio = [(r["damage"] + r["absorbed"]) / p for r, p in zip(nocrit, pre)]
        print(f"  taken / pre-armor median {med(ratio):.3f}")
        raw, mods = [], []
        for r, p in zip(nocrit, pre):
            m = 1.0 - r.get("vers_dr", 0) / 100.0
            for part in filter(None, r.get("taken_auras", "").split(",")):
                m *= 1.0 + int(part.split(":")[1]) / 100.0
            mods.append(m)
            raw.append(p / m)
        k = [r["armor"] * a / (1 - a) for r, a in zip(nocrit, arm) if a < 1 and r["armor"]]
        print(f"  damage-taken modifiers (auras x versatility) median {med(mods):.3f}; estimated raw swing median {med(raw):.0f}"
              f" (sorted {sorted(int(x/1000) for x in raw)} k); armor constant from armor and reduction median {med(k):.0f}")
        print(f"  taken / estimated raw median {med([(r['damage'] + r['absorbed']) / x for r, x in zip(nocrit, raw)]):.3f}")
        print(f"  before block and absorb (original) / estimated raw median {med([r['original'] / x for r, x in zip(nocrit, raw)]):.3f}"
              f" (sorted {sorted(round(r['original'] / x, 3) for r, x in zip(nocrit, raw))})")
        if "block_pct" in with_pre[0]:
            print(f"  block chance median {med([r['block_pct'] for r in with_pre]):.1f}% (min {min(r['block_pct'] for r in with_pre):.1f});"
                  f" critical block {med([r['crit_block_pct'] for r in with_pre]):.1f}%; parry {med([r['parry_pct'] for r in with_pre]):.1f}%;"
                  f" dodge {med([r['dodge_pct'] for r in with_pre]):.1f}%")
            allrows = [r for r in rows if "block_pct" in r]
            low = [r for r in allrows if r["block_pct"] < 100]
            print(f"  swings with block chance under 100% (no Shield Block): {len(low)}/{len(allrows)},"
                  f" outcomes {dict(collections.Counter(r['outcome'] for r in low))}")


def report_ref(path):
    d = json.load(open(path))
    ev = d["kills"][0]["events"]
    for spec in TANKS.values():
        rows = [e for e in ev if e["target"].startswith(spec) and e["source"] in (BOSS, "Echo of Jawae")]
        landed = [e for e in rows if e.get("unmitigatedAmount")]
        taken = [e["amount"] + e.get("absorbed", 0) for e in landed]
        ratio = [(e["amount"] + e.get("absorbed", 0)) / e["unmitigatedAmount"] for e in landed]
        print(f"== retail {spec}: {len(rows)} swings, {len(rows)-len(landed)} avoided")
        if landed:
            print(f"  per landed hit: taken median {med(taken):.0f} mean {statistics.mean(taken):.0f};"
                  f" amount mean {statistics.mean(e['amount'] for e in landed):.0f}; per swing (avoided as 0) {sum(taken)/len(rows):.0f}")
            print(f"  unmitigated median {med([e['unmitigatedAmount'] for e in landed]):.0f};"
                  f" taken / unmitigated median {med(ratio):.3f} (values {sorted(round(x,3) for x in ratio)})")
            print(f"  absorbed total {sum(e.get('absorbed',0) for e in landed)}")


if __name__ == "__main__":
    for spec, rows in ours(sys.argv[1], int(sys.argv[2])).items():
        report_ours(spec, rows)
    if len(sys.argv) > 3:
        report_ref(sys.argv[3])
