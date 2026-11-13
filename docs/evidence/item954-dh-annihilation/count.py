#!/usr/bin/env python3
"""Item 954 oracle: per rotation cast of Chaos Strike 162794 (as Annihilation 201427 or plain) and
Demon's Bite 344859 (-> 162243), did a `spellhit` of the strike's damage spell on the cast's target
follow within 1 s (Bots.log timestamps are 1 s resolution: same second or the next)?
Also counts `spellmiss:` lines (core miss records, when the build logs them), verifier `verified`
lines and `cast_unverified` events (bots-events.sqlite) per spell.

usage: count.py BOT LOGDIR [FROM_TS] [TO_TS]   (TS = 2026-11-13_04:40:00, UTC)
"""
import collections, datetime, glob, json, os, re, sqlite3, sys

bot, logdir = sys.argv[1], sys.argv[2]
lo = sys.argv[3] if len(sys.argv) > 3 else ""
hi = sys.argv[4] if len(sys.argv) > 4 else "9999"
files = sorted(glob.glob(os.path.join(logdir, "Bots.log.*")))
files = [f for f in files if not f.endswith(("-shm", "-wal"))] + [os.path.join(logdir, "Bots.log")]
TS = re.compile(r"^(\d{4}-\d\d-\d\d_\d\d:\d\d:\d\d) (.*)$")
lines = []
for f in files:
    with open(f, errors="replace") as fh:
        for raw in fh:
            m = TS.match(raw.rstrip("\n"))
            if m and lo <= m.group(1) <= hi:
                lines.append((m.group(1), m.group(2)))

def t(ts): return datetime.datetime.strptime(ts, "%Y-%m-%d_%H:%M:%S")

# damage spells per cast kind
KINDS = {
    "201427": ("Annihilation 162794->201427", ["227518", "201428"]),
    "162794": ("Chaos Strike 162794 (no override)", ["222031", "199547"]),
    "162243": ("Demon's Bite 344859->162243", ["162243"]),
}
override = {}
override_idx = {}
casts = []          # (idx, ts, kind, target)
hits = []           # (idx, ts, spell, victim, amount)
misses = []         # (idx, ts, spell, victim, result)
verified = collections.Counter()
for i, (ts, body) in enumerate(lines):
    m = re.match(rf"DEBUG{bot} cast (\d+) -> (\d+)$", body)
    if m:
        override[m.group(1)] = m.group(2); override_idx[m.group(1)] = i; continue
    m = re.match(rf"INFO Bot '{bot}' \[native\] rotation cast spell (162794|344859) on '(.*)' \(rotation line", body)
    if m:
        s = m.group(1)
        kind = override.pop(s, s)
        if s == "344859" and kind == "344859": kind = "162243"
        # An instant melee strike's own spellhit is written inside CastSpell, before this line: the
        # cast starts at its `cast S -> Y` line.
        start = override_idx.pop(s, i)
        casts.append((start, lines[start][0], kind, m.group(2))); continue
    m = re.match(rf"INFO spellhit: {bot} guid \d+ spell (\d+) -> (.*) amount (\d+) .*type dmg$", body)
    if m:
        hits.append((i, ts, m.group(1), m.group(2), int(m.group(3)))); continue
    m = re.match(rf"INFO spellmiss: {bot} guid \d+ spell (\d+) -> (.*) result (\S+)", body)
    if m:
        misses.append((i, ts, m.group(1), m.group(2), m.group(3))); continue
    m = re.match(rf"DEBUGBot '{bot}' rotation cast verified: spell (\d+) ", body)
    if m:
        verified[m.group(1)] += 1

used = set()
rows = collections.OrderedDict()
detail = []
for n, (i, ts, kind, target) in enumerate(casts):
    name, spells = KINDS[kind]
    r = rows.setdefault(kind, collections.Counter())
    r["casts"] += 1
    nxt = next((c[0] for c in casts[n + 1:] if c[2] == kind), len(lines))
    got = {}
    for s in spells:
        for (j, hts, hs, vic, amt) in hits:
            if j > i and hs == s and vic == target and amt > 0 and (j < nxt or s == "201428") and 0 <= (t(hts) - t(ts)).total_seconds() <= 1 and (j, s) not in used:
                got[s] = amt; used.add((j, s)); break
    miss = [(ms, res) for (j, mts, ms, vic, res) in misses if j > i and j < nxt and ms in spells and vic == target and 0 <= (t(mts) - t(ts)).total_seconds() <= 1]
    main = spells[0]
    if main in got: r["landed"] += 1
    elif miss: r["avoided"] += 1
    else: r["no_op"] += 1
    if len(spells) > 1 and spells[1] in got: r[f"landed_{spells[1]}"] += 1
    for ms, res in miss: r[f"miss_{ms}_{res}"] += 1
    detail.append(f"{ts} {kind} on '{target}': " + (", ".join(f"{s}={a}" for s, a in got.items()) or "no spellhit") + ("; miss " + ",".join(f"{a}:{b}" for a, b in miss) if miss else ""))

unver = collections.Counter(); why = collections.Counter()
db = os.path.join(logdir, "bots-events.sqlite")
if os.path.exists(db):
    con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
    ep = lambda ts: int(datetime.datetime.strptime(ts, "%Y-%m-%d_%H:%M:%S").replace(tzinfo=datetime.timezone.utc).timestamp() * 1000)
    q = "SELECT e.payload FROM event e JOIN bot b ON b.guid=e.guid WHERE b.name=? AND e.type='cast_unverified' AND e.t BETWEEN ? AND ?"
    for (p,) in con.execute(q, (bot, ep(lines[0][0]), ep(lines[-1][0]) + 999) if lines else []):
        d = json.loads(p)
        s = str(d.get("spell")); unver[s] += 1
        w = d.get("why", "")
        why[(s, "core miss record" if "hit result" in w else "nothing measurable")] += 1

print(f"window {lines[0][0] if lines else '-'} .. {lines[-1][0] if lines else '-'} UTC ({len(lines)} lines)")
print("| cast | casts | strike spellhit <=1s | avoided (core miss record) | no-op | 2nd strike landed | miss records |")
print("|---|---|---|---|---|---|---|")
for kind, r in rows.items():
    name, spells = KINDS[kind]
    second = r[f"landed_{spells[1]}"] if len(spells) > 1 else "-"
    mr = " ".join(f"{k[5:]}={v}" for k, v in r.items() if k.startswith("miss_")) or "0"
    print(f"| {name} | {r['casts']} | {r['landed']} | {r['avoided']} | {r['no_op']} | {second} | {mr} |")
print()
print("verifier (window): " + ", ".join(f"{s}: verified {verified[s]} / unverified {unver[s]}" for s in ("201427", "162794", "162243")))
print("unverified by reason: " + (", ".join(f"{s} {k}={v}" for (s, k), v in sorted(why.items())) or "none"))
print()
print("\n".join(detail))
