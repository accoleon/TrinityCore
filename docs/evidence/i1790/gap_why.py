"""Per ranged damage dealer and kill: active %, idle seconds by cause and by Combat.rotation.idle reason.

usage: python3 -I gap_why.py <bots-events.sqlite> [--gaps] [--enc N,...]

A gap's cause is the first walk-class event that precedes or falls in it (stand_walk trigger, soak, arena_walk_in,
walk_out, hazard_escape), else the most common not_cast gate inside it (gap_causes.py's classification). Inside each
gap the time is split by the rotation's idle reason: each Combat.rotation.idle event holds its reason until the next
one, at most 1.2 s (the event repeats every second while the reason holds); time with no idle event is `no_tick`
(the rotation tick returned before its walk: a cast or channel under way, a tactic, a resurrection).
A gap with no walk event is `cast_lost:target_died` when a cast in it failed at cast end on a dead target
(SPELL_FAILED_BAD_TARGETS), `cast_lost:interrupted` when one was interrupted, `hazard_avoid` when the hazard
avoidance moved the bot in it, else `still:<most common not_cast gate>`.
Required movement: hazard_avoid, soak, arena_walk_in, walk_out, hazard_escape, stand_walk triggers hazard / hazard_slot / no_go,
and impact_due cast holds.
"""
import collections
import json
import sqlite3
import sys

F = sys.argv[1]
show_gaps = '--gaps' in sys.argv
only = None
if '--enc' in sys.argv:
    only = {int(x) for x in sys.argv[sys.argv.index('--enc') + 1].split(',')}
db = sqlite3.connect(f"file:{F}?mode=ro", uri=True)
RANGED = "role='dps' and class in (8,9,5,7,11,13) and spec not in (263,103,577,581)"
REQUIRED = ('hazard_avoid', 'soak', 'arena_walk_in', 'walk_out', 'hazard_escape', 'walk:hazard', 'walk:hazard_slot', 'walk:no_go',
            'still:impact_due', 'still:hazard_escape')


def required(cat):
    return any(cat == r or cat.startswith(r + ':') for r in REQUIRED)


def classify(g, a, b):
    ev = db.execute("select type,payload from event where guid=? and t between ? and ? and type in "
                    "('stand_walk','soak','arena_walk_in','walk_out','hazard_escape') order by t", (g, a - 1500, b)).fetchall()
    for ty, pl in ev:
        pl = json.loads(pl)
        if ty == 'stand_walk':
            return 'walk:' + pl['trigger'] + (':echo' if 'Echo' in pl.get('target', '') else ''), pl
        return ty, pl
    lost = db.execute("select payload from event where guid=? and type='cast_cancelled' and t between ? and ?", (g, a, b + 100)).fetchall()
    for (pl,) in lost:
        pl = json.loads(pl)
        if 'BAD_TARGETS' in pl['result']:
            return 'cast_lost:target_died', pl
        if pl['cancel_site'].startswith('interrupt'):
            return 'cast_lost:interrupted', pl
    if db.execute("select 1 from event where guid=? and t between ? and ? and ((type='claim' and payload like '%UpdateCombatHazardAvoidance%')"
                  " or (type='leg' and payload like '%\"caller\":\"hazard\"%'))", (g, a - 500, b)).fetchone():
        return 'hazard_avoid', None
    gates = collections.Counter()
    for (pl,) in db.execute("select payload from event where guid=? and t between ? and ? and type='cast'", (g, a, b)):
        pl = json.loads(pl)
        if pl.get('what') != 'not_cast':
            continue
        if pl.get('gate') == 'out_of_range' and (pl.get('max_range') or 0) <= 8:
            continue
        gates[pl.get('gate')] += 1
    return 'still:' + (gates.most_common(1)[0][0] if gates else 'none'), None


def why_split(g, a, b):
    out = collections.Counter()
    rows = db.execute("select t,payload from event where guid=? and feature='rotation' and type='idle' and t between ? and ? "
                      "order by t", (g, a, b)).fetchall()
    cur = a
    prev = None
    for t, pl in rows:
        if prev is None:
            if t - cur > 0:
                out['no_tick'] += t - cur
        else:
            pt, pk = prev
            held = min(t - pt, 1200)
            out[pk] += held
            if t - pt > held:
                out['no_tick'] += t - pt - held
        pl = json.loads(pl)
        k = pl['why'] + (':moving' if pl.get('moving') else '')
        prev = (t, k)
    if prev is None:
        out['no_tick'] += b - a
    else:
        pt, pk = prev
        held = min(b - pt, 1200)
        out[pk] += held
        out['no_tick'] += b - pt - held
    return out


encs = {r[0]: r for r in db.execute("select id,opened_ms,ended_ms,result from encounter where encounter_id=3470")}
players = db.execute(f"select encounter,guid,name,spec,present_ms,active_ms from encounter_player where {RANGED} "
                     "order by encounter,name").fetchall()
tot_cat = collections.Counter()
tot_why = collections.Counter()
cross = collections.defaultdict(collections.Counter)
summary = []
for enc, g, nm, spec, present, active in players:
    if enc not in encs or (only and enc not in only):
        continue
    _, a, b, res = encs[enc]
    cats = collections.Counter()
    whys = collections.Counter()
    for (p,) in db.execute("select payload from event where guid=? and type='idle_gap' and t between ? and ?", (g, a, b + 2000)):
        p = json.loads(p)
        s = p['gap_ms'] / 1000
        k, wpl = classify(g, p['from_t'], p['to_t'])
        w = why_split(g, p['from_t'], p['to_t'])
        cats[k] += s
        for wk, ms in w.items():
            whys[wk] += ms / 1000
            cross[k][wk] += ms / 1000
        if show_gaps:
            top = ', '.join(f"{wk} {ms / 1000:.1f}" for wk, ms in w.most_common(3))
            extra = ''
            if wpl and 'dest_yd' in wpl:
                extra = f" dest {wpl['dest_yd']:.0f}yd slot {wpl.get('slot_yd', -1):.0f}yd target {wpl.get('target', '')}"
            print(f"{enc} {nm:13s} {(p['from_t'] - a) / 1000:6.1f}s +{s:4.1f}s {k:28s} [{top}]{extra}")
    # Pushback: landed cast-time casts that ran past their cast time (face_hold to face_hold_end landed). The metric
    # counts that time from the cast-start fix on; the raw column takes it back out (the metric before the fix).
    ext = 0.0
    start = None
    for t, pl in db.execute("select t,payload from event where guid=? and type='cast' and t between ? and ? and "
                            "(payload like '%\"what\":\"face_hold\"%' or payload like '%face_hold_end%') order by t", (g, a, b)):
        pl = json.loads(pl)
        if pl['what'] == 'face_hold':
            start = (t, pl.get('cast_ms', 0), pl['spell'])
        elif start and pl.get('outcome') == 'landed' and pl['spell'] == start[2]:
            ext += max(t - start[0] - start[1], 0) / 1000
            start = None
    req = sum(v for k, v in cats.items() if required(k))
    idle = sum(cats.values())
    present_s = present / 1000
    active_s = active / 1000
    out_req = active_s / (present_s - req) if present_s > req else 0
    summary.append((enc, nm, spec, present_s, active_s, idle, req, out_req, cats, whys, ext))
    tot_cat.update(cats)
    tot_why.update(whys)

print("enc name          spec  present  active  act%   idle   req  out-req%  pushback  (on fixed metric: act% and out-req% are corrected; "
      "on the baseline the metric is raw)")
for enc, nm, spec, ps, acts, idle, req, outr, cats, whys, ext in summary:
    top = ', '.join(f"{k} {v:.1f}" for k, v in cats.most_common(4))
    print(f"{enc:3d} {nm:13s} {spec:4d} {ps:7.1f} {acts:7.1f} {100 * acts / ps:5.1f} {idle:6.1f} {req:5.1f} {100 * outr:6.1f}"
          f"   {ext:5.1f}   {top}")
raw = sorted(100 * (s[4] - s[10]) / (s[3] - s[6]) for s in summary)
if raw:
    print(f"\nout-req% with the pushback taken back out (the metric before its fix; meaningful on a fixed-metric wave): "
          f"min {raw[0]:.1f} median {raw[len(raw) // 2]:.1f}; {sum(v >= 90 for v in raw)}/{len(raw)} at >= 90%")
vals = sorted(100 * s[7] for s in summary)
if vals:
    print(f"\noutside-required active%: min {vals[0]:.1f} median {vals[len(vals) // 2]:.1f}; "
          f"{sum(v >= 90 for v in vals)}/{len(vals)} at >= 90%")
tot = sum(tot_cat.values())
print(f"\nidle seconds by cause (total {tot:.1f} s)")
for k, v in tot_cat.most_common():
    print(f"  {k:32s} {v:7.1f}s {100 * v / tot:4.1f}%  {'required' if required(k) else ''}")
print("\nidle seconds by rotation.idle reason")
for k, v in tot_why.most_common(20):
    print(f"  {k:48s} {v:7.1f}s")
print("\ncause x reason (top 4 reasons per cause)")
for k, _ in tot_cat.most_common(8):
    print(f"  {k:28s} " + ', '.join(f"{wk} {v:.1f}" for wk, v in cross[k].most_common(4)))
