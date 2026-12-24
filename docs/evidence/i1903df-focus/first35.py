#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# dependencies = ["click>=8.5,<9"]
# ///
"""The first gather against "the Spirit of Hunger dead at most 37 s after its first hit": per party its life, the Feasts, the damage on all and on it in the
first 35 s, what each member aims and deals beside its logged player, what is missing by aim and by damage, and what took a dealer off it.

first35.py MPLUS_COMPARE_DIR NAME=ARCHIVE ...
"""
import importlib.machinery
import importlib.util
import json
import sys
from collections import defaultdict

SPIRIT, FEAST, HEALTH, SPAN = 245855, 1238725, 41.0, 35
PAIRS = {"aa": 26019547, "ab": 26582959, "ad": 26976463, "ae": 27177711, "af": 27217303, "ag": 27263458}
sys.path.insert(0, sys.argv[1])
loader = importlib.machinery.SourceFileLoader("mpc", sys.argv[1] + "/mplus-compare")
spec = importlib.util.spec_from_loader("mpc", loader)
MC = importlib.util.module_from_spec(spec)
sys.modules["mpc"] = MC
loader.exec_module(MC)
cache = MC.WclCache("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs")


def table(side):
    hits = [h for h in side["hits"] if h[4] == SPIRIT]
    zero = min(h[0] for h in hits)
    key = min(hits)[5]
    end = max(h[0] for h in hits if h[5] == key)
    out = {}
    for m, sp in side["members"].items():
        mine = [h for h in side["hits"] if h[1] == m and zero <= h[0] < zero + SPAN]
        casts = [c for c in side["casts"] if c[1] == m and c[3] and zero <= c[0] <= min(zero + SPAN, end)]
        out[sp] = (sum(h[3] for h in mine if h[5] == key) / 1e6, sum(h[3] for h in mine) / 1e6, sum(c[3] == SPIRIT for c in casts), len(casts))
    return zero, end - zero, out


def off(P, zero, until):
    """Seconds each dealer's assist target was another creature than the Spirit, by what chose it."""
    start, stop = P.start + int(zero * 1000), P.start + int((zero + until) * 1000)
    who = dict(P.db.q("select m.guid, m.spec from keystone_member m join keystone_run k on k.id=m.keystone_run where k.run_id=? and k.instance_id=?", P.run, P.instance))
    total, now = defaultdict(lambda: defaultdict(float)), {}
    rows = P.db.q("select guid, t, payload from event_row where run_id=? and type='assist' and t between ? and ? order by t", P.run, start - 8000, stop)
    for guid, t, payload in rows:
        d = json.loads(payload)
        if guid not in who or d.get("what") != "attack":
            continue
        if guid in now:
            why, since = now[guid]
            total[guid][why] += max(0, t - max(since, start))
        aided = d.get("aided") or ""
        why = "" if d.get("entry") == SPIRIT else aided + (":" + d["reason"] if aided == "set_aside" else "") if aided in ("held_spot", "set_aside", "chain_gather", "escort") \
            else " ".join(w for w in (d.get("reason") or "pick").split() if not w.isdigit())[:42]
        now[guid] = (why, t)
    for guid, (why, since) in now.items():
        total[guid][why] += max(0, stop - max(since, start))
    return {who[g]: {k: round(v / 1000, 1) for k, v in sorted(x.items(), key=lambda y: -y[1]) if k and v >= 500} for g, x in total.items()}


for arg in sys.argv[2:]:
    name, path = arg.split("=")
    ours = {P.suffix: P for P in MC.Ours(path).parties(None, None)}
    print(f"\n# {name}")
    for suffix, run in PAIRS.items():
        P = next((p for s, p in ours.items() if s.endswith(suffix)), None)
        if not P:
            continue
        log = table(MC.align.ref_side(MC.resolve_ref(str(run), cache), 0, 110))
        zero, life, us = table(MC.align.our_side(P, 0, 130))
        ticks = [(t - P.start) / 1000 - zero for (t,) in P.db.q("select t from damage_taken where run_id=? and instance_id=? and spell=? order by t", P.run, P.instance, FEAST)]
        feasts = [t for i, t in enumerate(ticks) if 0 <= t <= life + 2 and (i == 0 or t - ticks[i - 1] > 3)]
        dead = [(t - P.start) / 1000 - zero for (t,) in P.db.q("select t from event_row where run_id=? and instance_id=? and type='died' order by t", P.run, P.instance)]
        on, every = (sum(x[i] for x in us.values()) for i in (0, 1))
        lon, lall = (sum(x[i] for x in log[2].values()) for i in (0, 1))
        aim = every * lon / lall - on       # what our own damage would put on it at the log's share
        print(f"{suffix} {'PASS' if life <= 37 else 'FAIL'}: Spirit lived {life:.1f} s (log {log[1]:.1f}), Feasts {[round(f) for f in feasts]}, deaths in its life {[round(t) for t in dead if 0 <= t <= life]}; "
              f"{SPAN} s: all {every:.0f} M (log {lall:.0f}), on it {on:.1f} M (log {lon:.1f}), short of the log {lon - on:.1f} = aim {aim:.1f} + damage {lon - on - aim:.1f}")
        left = off(P, zero, min(SPAN, life))
        for sp, (d, a, n, k) in log[2].items():
            if "Restoration" in sp:
                continue
            o = us.get(sp, (0, 0, 0, 0))
            spec_id = next((i for i, x in MC.SPEC_NAMES.items() if x == sp), None)
            print(f"   {sp:20s} casts on it log {n:2d}/{k:2d} ours {o[2]:2d}/{o[3]:2d} | M on it log {d:4.1f} ours {o[0]:4.1f} | off it {left.get(spec_id, {})}")
