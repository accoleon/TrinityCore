"""Item 1294: per Subtlety rogue damage per in-combat second (item 1287's analyze.py method), damage by spell,
Slice and Dice 315496 uptime, Shadow Blades 121471 casts, Combat.rotation.pool spans and NO_POWER refusals for 1752.

usage: python3 -I analyze.py <window.sqlite> <run_id> [<Server.log>]

In-combat time = the sum of Combat.rotation.fight_end `ms`; a fight is [t - ms, t]. The window ends at the party's
Lord Godfrey 46964 kill or the window's last event (item 1287's cut).

Slice and Dice uptime (no aura event exists): a timeline of the aura's expiry per bot, rebuilt from the bot's
accepted casts. A Slice and Dice cast (cast_verified 315496) at t sets expiry = max(expiry, t + 6000 + 6000 x CP)
(SpellDuration 599: 6000 + DurationPerResource 6000 per combo point; the rule casts at 2 or 3 combo points, so the
low bound takes 2 and the high bound 3). An Eviscerate (cast_verified/cast_unverified 196819, in order) is matched to
the bot's k-th `Cut to the Chase:` Server.log line (spells.rogue debug), whose snd_after_ms sets expiry = t +
snd_after_ms exactly (when the line count differs from the cast count, the bound model adds 3 s x 4 (low) / 5 (high)
combo points instead). Uptime = the overlap of [cast, expiry] intervals with the fights, over in-combat time.
"""
import collections
import json
import re
import sqlite3
import sys

db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
run = int(sys.argv[2])
log = sys.argv[3] if len(sys.argv) > 3 else None
cur = db.cursor()
names = {g: (n, c) for g, n, c in cur.execute("select guid,name,class from bot")}
party = {}
kill = {}
for g, p, t in cur.execute("select guid,payload,t from event where run_id=? and type='enter'", (run,)):
    j = json.loads(p)
    if j['what'] == 'member':
        party[g] = j['group']
tmax = cur.execute("select max(t) from event where run_id=?", (run,)).fetchone()[0]
for p, t in cur.execute("select payload,t from event where run_id=? and type='kill' and json_extract(payload,'$.entry')=46964", (run,)):
    kill[json.loads(p)['group']] = t


def end(g):
    return kill.get(party[g], tmax)


spec = {}
for g, p in cur.execute("select guid,payload from event where feature='spec' and payload like '%\"to_name\"%' order by id"):
    spec[g] = json.loads(p)['to_name']
main = {}
for g, p in cur.execute("select guid,payload from event where feature='gear' and type='equipped' order by t"):
    j = json.loads(p)
    if j.get('slot') == 15:
        main[g] = j['item']

rogues = [g for g in party if names[g][1] == 4]
tot = collections.Counter()
bys = collections.defaultdict(collections.Counter)
fights = collections.defaultdict(list)
for g, t, p in cur.execute("select guid,t,payload from event where run_id=? and type='done' and feature='damage'", (run,)):
    if g in rogues and t <= end(g):
        j = json.loads(p)
        tot[g] += j['amount']
        key = 'melee' if j['kind'] == 'melee' else {53: 'backstab_53', 196819: 'eviscerate_196819'}.get(j['spell'], 'other')
        bys[g][key] += j['amount']
        if key == 'other':
            bys[g]['other_%d' % j['spell']] += j['amount']
for g, t, p in cur.execute("select guid,t,payload from event where run_id=? and type='fight_end'", (run,)):
    if g in rogues and t <= end(g):
        fights[g].append((t - json.loads(p)['ms'], t))

casts = collections.defaultdict(list)   # (t, spell)
for g, t, ty, p in cur.execute("select guid,t,type,payload from event where run_id=? and type in ('cast_verified','cast_unverified') order by id", (run,)):
    if g in rogues and t <= end(g):
        s = json.loads(p)['spell']
        if s in (315496, 196819, 121471):
            casts[g].append((t, s, ty))
pool = collections.defaultdict(lambda: [0, 0, collections.Counter(), collections.Counter()])
for g, t, p in cur.execute("select guid,t,payload from event where run_id=? and type='pool' and feature='rotation'", (run,)):
    if g in rogues and t <= end(g):
        j = json.loads(p)
        if j['what'] == 'close':
            pool[g][0] += 1
            pool[g][1] += j['waited_ms']
            pool[g][2][(j['spell'], j['outcome'])] += 1
        else:
            pool[g][3][j['spell']] += 1
refused = collections.defaultdict(lambda: [0, 0, []])
for g, t, p in cur.execute("select guid,t,payload from event where run_id=? and type='cast_refused'", (run,)):
    j = json.loads(p)
    if g in rogues and t <= end(g) and j['spell'].startswith('1752') and j['result'] == 'SPELL_FAILED_NO_POWER':
        refused[g][0] += 1
        refused[g][1] += 1 if j.get('again') else 0
        refused[g][2].append(t)
override = collections.Counter()
for g, t, p in cur.execute("select guid,t,payload from event where run_id=? and type='cast' and feature='rotation' and json_extract(payload,'$.what')='override'", (run,)):
    if g in rogues and t <= end(g):
        override[g] += 1

ctc = collections.defaultdict(list)
if log:
    rx = re.compile(r"Cut to the Chase: caster '(\w+)' spell (\d+) combo_points (\d+) per_point_s (\d+) snd_before_ms (\d+) snd_after_ms (\d+)")
    for line in open(log, errors='replace'):
        m = rx.search(line)
        if m:
            ctc[m.group(1)].append(tuple(int(x) for x in m.groups()[1:]))


def uptime(g, high):
    n = names[g][0]
    evis = [c for c in casts[g] if c[1] == 196819]
    exact = len(ctc[n]) >= len(evis) and len(evis) > 0
    ivs = []
    start = None
    expiry = 0
    k = 0
    for t, s, _ in casts[g]:
        if s == 315496:
            if t >= expiry:
                if start is not None:
                    ivs.append((start, expiry))
                start = t
            expiry = max(expiry, t + 6000 + 6000 * (3 if high else 2))
        elif s == 196819:
            if exact:
                after = ctc[n][k][4]
                k += 1
            else:
                after = (max(expiry - t, 0) + 3000 * (5 if high else 4))
            if t >= expiry:
                if start is not None:
                    ivs.append((start, expiry))
                start = t
            expiry = t + after
    if start is not None:
        ivs.append((start, expiry))
    up = 0
    for a, b in fights[g]:
        for x, y in ivs:
            up += max(0, min(b, y) - max(a, x))
    return up, exact


rows = []
dps = []
for g in sorted(rogues, key=lambda g: (party[g], g)):
    n = names[g][0]
    ms = sum(b - a for a, b in fights[g])
    if not ms:
        continue
    d = round(tot[g] / (ms / 1000))
    dps.append((d, n))
    sec = ms / 1000
    lo, exact = uptime(g, False)
    hi, _ = uptime(g, True)
    bs = bys[g]
    sb = sum(1 for c in casts[g] if c[1] == 121471)
    snd = sum(1 for c in casts[g] if c[1] == 315496)
    ev = sum(1 for c in casts[g] if c[1] == 196819)
    rt = sorted(refused[g][2])
    mingap = min((b - a for a, b in zip(rt, rt[1:])), default=None)
    buckets = collections.Counter(t // 5000 for t in rt)
    others = ' '.join(f"{k[6:]}:{round(v / sec)}" for k, v in sorted(bs.items()) if k.startswith('other_'))
    print(f"{party[g][-2:]} {n} {spec.get(g, '?')} mh={main.get(g)} dmg={tot[g]} combat_ms={ms} dps={d} | "
          f"melee={round(bs['melee'] / sec)} backstab53={round(bs['backstab_53'] / sec)} evisc196819={round(bs['eviscerate_196819'] / sec)} "
          f"other={round(bs['other'] / sec)} ({others}) | snd_casts={snd} evisc_casts={ev} ctc_lines={len(ctc[n])} "
          f"snd_uptime={lo / ms:.0%}..{hi / ms:.0%} ({'exact Eviscerate' if exact else 'bounded Eviscerate'}) | shadow_blades={sb} | "
          f"pool_spans={pool[g][0]} waited_ms={pool[g][1]} open_by_spell={dict(pool[g][3])} close={dict(pool[g][2])} | "
          f"nopower_1752={refused[g][0]} again={refused[g][1]} max_per_5s_bucket={max(buckets.values(), default=0)} "
          f"min_gap_ms={mingap} override_rows={override[g]}")
dps.sort()
print("subtlety", len(dps), "median", dps[len(dps) // 2][0], "worst", dps[0])
print("godfrey kills:", sorted(kill))
