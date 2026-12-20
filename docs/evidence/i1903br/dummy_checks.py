#!/usr/bin/env python3
"""Per-fix dummy checks of item 1903's spell batch over one telemetry run.

usage: dummy_checks.py EVENTS.sqlite RUN_ID [LAST_SECONDS]

Reads `Combat damage done`, `Combat heal done` and `Combat rotation cast_verified` rows of the staged party
(dummy-party.stage) for one run_id and prints one block per fix.
"""
import json
import sqlite3
import statistics
import sys
from collections import defaultdict

ROGUE, ARMS, FERAL, BREW, RESTO = "Saedragliax", "Tretrarreis", "Tuflashor", "Viadok", "Kukokarn"


def load(path, run, last=None):
    db = sqlite3.connect(f"file:{path}?mode=ro", uri=True)
    names = dict(db.execute("SELECT guid, name FROM bot"))
    rows = []
    for guid, t, feature, typ, payload in db.execute(
            "SELECT guid, t, feature, type, payload FROM event WHERE run_id=? AND subsystem='Combat' "
            "AND ((feature='damage' AND type='done') OR (feature='heal' AND type='done') "
            "OR (feature='rotation' AND type='cast_verified'))", (run,)):
        p = json.loads(payload)
        rows.append((t, names.get(guid, str(guid)), feature, p))
    rows.sort(key=lambda r: r[0])
    if last and rows:
        end = rows[-1][0]
        rows = [r for r in rows if r[0] >= end - last * 1000]
    return rows


def dmg(rows, who, spell=None):
    return [(t, p) for t, n, f, p in rows if n == who and f == "damage" and (spell is None or p.get("spell") == spell)]


def casts(rows, who, spell):
    return [t for t, n, f, p in rows if n == who and f == "rotation" and p.get("spell") == spell]


def span(rows):
    ts = [r[0] for r in rows if r[2] == "damage"]
    return (max(ts) - min(ts)) / 1000.0 if ts else 0.0


def blade_flurry(rows):
    print("== Blade Flurry 22482: copies per source hit (<= 7), never on the source hit's target")
    hits = dmg(rows, ROGUE)
    by_t = defaultdict(list)
    for t, p in hits:
        by_t[t].append(p)
    per_source, on_source, clusters = [], 0, 0
    for t, ps in by_t.items():
        copies = [p for p in ps if p.get("spell") == 22482]
        sources = [p for p in ps if p.get("spell") not in (22482, 331850, 429951, 271881, 315585, 1306639, 1306635, 1310088,
                                                             1310209, 1286970, 1287663, 1305374, 1305395)]
        if not copies or not sources:
            continue
        clusters += 1
        per_source.append(len(copies) / len(sources))
        src_targets = {p["target_guid"] for p in sources}
        if len(sources) == 1:
            on_source += sum(1 for p in copies if p["target_guid"] in src_targets)
    total = len([1 for _, p in hits if p.get("spell") == 22482])
    if per_source:
        print(f"  22482 rows {total}; source instants {clusters}; copies per source: median {statistics.median(per_source):.1f}, "
              f"max {max(per_source):.1f}; copies on a single source's own target: {on_source}")
    d = [p for _, p in hits if p.get("spell") in (331850, 429951)]
    print(f"  initial strike rows: 331850 {sum(1 for p in d if p['spell'] == 331850)}, 429951 {sum(1 for p in d if p['spell'] == 429951)}")


def slayer(rows):
    print("== Arms: Slayer's Strike 445579 per Cleave 845 cast; Reap the Storm 446005 volleys")
    ss = sorted({t for t, _ in dmg(rows, ARMS, 445579)})
    reap = sorted({t for t, _ in dmg(rows, ARMS, 446005)})
    cleave_hits = defaultdict(int)
    for t, _ in dmg(rows, ARMS, 845):
        cleave_hits[t] += 1
    volleys = sorted(cleave_hits)
    multi = [t for t in volleys if cleave_hits[t] >= 3]
    after = sum(1 for c in multi if any(0 <= s - c <= 700 for s in ss))
    print(f"  Cleave volleys {len(volleys)} (median {statistics.median(cleave_hits.values()) if cleave_hits else 0} targets), "
          f"{len(multi)} on 3+ targets; Slayer's Strike volleys {len(ss)}; 3+-target Cleaves followed by a Slayer's Strike within 0.7 s: {after}")
    print(f"  Reap the Storm volleys {len(reap)}; min gap {min((b - a for a, b in zip(reap, reap[1:])), default=0)} ms")
    g = defaultdict(set)
    for t, p in dmg(rows, None if False else ARMS, 1306624):
        g[t].add(p["target_guid"])
    print(f"  Perfected Guillotine 1306624: {len(g)} volleys, hits per volley {statistics.mean(len(v) for v in g.values()) if g else 0:.2f}")


def feral(rows):
    print("== Feral: Rampant Ferocity 391710 per hit and per bite")
    rf = dmg(rows, FERAL, 391710)
    by_t = defaultdict(list)
    for t, p in rf:
        by_t[t].append(p["amount"])
    if by_t:
        print(f"  {len(rf)} hits in {len(by_t)} bites; targets per bite median {statistics.median(len(v) for v in by_t.values())}; "
              f"per hit median {statistics.median(a for v in by_t.values() for a in v):.0f}")


def brew(rows):
    print("== Brewmaster: Niuzao's Stomp 227291 per Blackout Kick 205523; Breath of Fire burn 123725")
    bok = casts(rows, BREW, 205523)
    niu = casts(rows, BREW, 132578)
    stomp = [(t, p) for t, n, f, p in rows if f == "damage" and p.get("spell") == 227291]
    st = defaultdict(int)
    for t, p in stomp:
        st[t] += 1
    print(f"  Invoke Niuzao casts {len(niu)}, Blackout Kick casts {len(bok)}, Stomp volleys {len(st)} "
          f"(targets per volley median {statistics.median(st.values()) if st else 0}), Stomp per hit median "
          f"{statistics.median(p['amount'] for _, p in stomp) if st else 0}")
    if niu:
        n0 = niu[0]
        inside = [b for b in bok if n0 <= b <= n0 + 25000]
        print(f"  Blackout Kicks inside the first Niuzao's 25 s: {len(inside)}, Stomp volleys there: {sum(1 for t in st if n0 <= t <= n0 + 26000)}")
    melee = [p["amount"] for t, n, f, p in rows if f == "damage" and p.get("source_entry") == 73967 and p.get("kind") == "melee"]
    if melee:
        print(f"  Niuzao melee per hit median {statistics.median(melee):.0f} ({len(melee)} swings)")
    burn = dmg(rows, BREW, 123725)
    tg = defaultdict(list)
    for t, p in burn:
        tg[p["target_guid"]].append(t)
    gaps = [b - a for v in tg.values() for a, b in zip(sorted(v), sorted(v)[1:]) if b - a < 4000]
    print(f"  burn ticks {len(burn)} on {len(tg)} targets; tick gap median {statistics.median(gaps) if gaps else 0} ms; "
          f"Breath of Fire casts {len(casts(rows, BREW, 115181))}")


def resto(rows):
    print("== Restoration: Acid Rain 378597 volley interval; Ancestral Awakening 382311")
    ar = sorted({t for t, _ in dmg(rows, RESTO, 378597)})
    gaps = [b - a for a, b in zip(ar, ar[1:])]
    if gaps:
        buckets = defaultdict(int)
        for g in gaps:
            buckets[round(g / 100) / 10] += 1
        top = sorted(buckets.items(), key=lambda kv: -kv[1])[:6]
        print(f"  Acid Rain volleys {len(ar)}; interval peaks (s: count) {top}")
    heals = [(t, p) for t, n, f, p in rows if n == RESTO and f == "heal"]
    aa = [p for _, p in heals if p.get("spell") == 382311]
    src = [p for _, p in heals if p.get("spell") in (77472, 61295)]
    print(f"  Healing Wave + Riptide heals {len(src)}, Ancestral Awakening heals {len(aa)}"
          + (f", per heal median {statistics.median(p.get('amount', 0) for p in aa):.0f}, targets {sorted({p.get('target') for p in aa})}" if aa else ""))


def main():
    path, run = sys.argv[1], int(sys.argv[2])
    rows = load(path, run, int(sys.argv[3]) if len(sys.argv) > 3 else None)
    print(f"run {run}: {len(rows)} rows, {span(rows):.0f} s of damage")
    for check in (blade_flurry, slayer, feral, brew, resto):
        check(rows)


if __name__ == "__main__":
    main()
