"""squallplay.py ARCHIVE: every Raging Squall 1235623 cast at a member: how late the bots had its spots after the script's begin, how far the stored spots lie from where the first impacts' summons (244696) stood,
when each member was out of its own spot (5.5 yd), hits of 1235635, touches of 1235641."""
import sys, re, collections
from common import *
snaps = [(t, json.loads(p)) for t, p in c.execute("select t,payload from event_row where feature='avoid' and type='hazard' and payload like '%spot_snapshot%'")]
snaps = [(t, p) for t, p in snaps if p.get('trigger_spell_id') == 1235623]
n = members = moved = 0; late = []; far = []; goes = []
for t, p in snaps:
    k = next((k for k, v in KEYS.items() if v[2] == p['instance'] and v[3] <= t <= v[4]), None)
    if k is None: continue
    n += 1; b = t - p['cast_elapsed_ms']; pts = [tuple(map(float, m)) for m in re.findall(r'\((-?[\d.]+),(-?[\d.]+)\)', p['players'])]
    new = {}
    for tt, u, x, y in c.execute("select t,unit,x/100.,y/100. from creature_sample s join unit u on u.id=s.unit where u.entry=244696 and s.run_id=? and s.instance_id=? and t between ? and ? order by t", (KEYS[k][1], KEYS[k][2], b - 1500, b + 4600)):
        new.setdefault(u, (tt, x, y))
    land = [(x, y) for tt, x, y in new.values() if tt > b + 2500]
    if land and pts: far.append(max(min(math.dist(s, l) for s in pts) for l in land))
    line = []
    for g in guids(k):
        v = c.execute("select t,x/100.,y/100. from member_sample where guid=? and t between ? and ? order by t", (g, b - 700, b + 3600)).fetchall()
        if len(v) < 3: continue
        s0 = min(v, key=lambda r: abs(r[0] - b))[1:]; own = min(pts, key=lambda s: math.dist(s, s0)) if pts else s0
        out = next((tt - b for tt, x, y in v if tt >= b and math.dist((x, y), own) > 5.5), None); members += 1
        if out is not None: moved += 1; late.append(out / 1000)
        goes.append(math.dist(v[-1][1:], own))
        h = c.execute("select t,health_removed,absorbed from damage_taken where guid=? and spell=1235635 and t between ? and ?", (g, b + 1500, b + 6500)).fetchall()
        for tt, hp, ab in h: line.append(f"HIT {who(g)} +{(tt - b) / 1000:.1f} s {hp // 1000} K {ab // 1000} K absorbed, left its spot at {out}")
    if line: print(KEYS[k][0], f'{sec(k, b):.1f}', 'scripted' if p.get('scripted') else 'seen', '; '.join(line))
late.sort(); goes.sort(); far.sort()
print('casts', n, 'scripted', sum(bool(p.get('scripted')) for _, p in snaps), 'members', members, 'left their own spot', moved, 'seconds median/p90', late[len(late) // 2:len(late) // 2 + 1], late[len(late) * 9 // 10:len(late) * 9 // 10 + 1], 'yards median', f'{goes[len(goes) // 2]:.1f}' if goes else '')
print('worst distance of an impact from the stored spots, a cast: median, p90, max', [f'{far[int((len(far) - 1) * q)]:.1f}' for q in (.5, .9, 1)] if far else '')
g = ','.join(map(str, MEMBERS))
runs = ','.join(str(v[1]) for v in KEYS.values())
print('strikes 1235635 on members', c.execute(f'select count(*) from damage_taken where spell=1235635 and run_id in ({runs}) and guid in ({g})').fetchone()[0], 'touches 1235641', c.execute(f'select count(*) from damage_taken where spell=1235641 and run_id in ({runs}) and guid in ({g})').fetchone()[0])
fc = collections.Counter(json.loads(p)['why'] for p, in c.execute("select payload from event_row where feature='avoid' and type='hazard' and payload like '%\"finish_cast\"%'"))
print('casts finished in a hazard', dict(fc), 'broken off', c.execute("select count(*) from event_row where feature='avoid' and type='hazard' and payload like '%\"cancel_cast\"%'").fetchone()[0])
