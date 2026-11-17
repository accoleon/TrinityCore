import re, sys, collections
# usage: count2.py <Bots.log> [<from HH:MM:SS> <to HH:MM:SS>]  - run 2 counts (CC separate, side facing)
CLS = {1:'warrior',2:'paladin',3:'hunter',4:'rogue',5:'priest',6:'deathknight',7:'shaman',8:'mage',9:'warlock',10:'monk',11:'druid',12:'demonhunter',13:'evoker'}
f = sys.argv[1]; lo = sys.argv[2] if len(sys.argv) > 2 else None; hi = sys.argv[3] if len(sys.argv) > 3 else None
c = collections.Counter(); per = collections.defaultdict(collections.Counter)
sites = collections.Counter(); side = collections.Counter(); seg = []; cc = collections.Counter()
for line in open(f, errors='replace'):
    t = re.search(r'(\d\d:\d\d:\d\d)', line)
    if lo and t and not (lo <= t.group(1) <= hi): continue
    m = re.search(r"Bot '([^']+)' (swing_bad_facing|facing_refused|combat_facing_end|face_hold_end|face_hold backward_move|face_hold|melee_side_facing):", line)
    if not m: continue
    kind = m.group(2)
    cl = re.search(r' class (\d+) spec (\d+)', line)
    k = '%s/%s' % (CLS.get(int(cl.group(1)), cl.group(1)), cl.group(2)) if cl else 'bot:' + m.group(1)
    if kind in ('swing_bad_facing', 'facing_refused') and ('outcome crowd_control' in line):
        cc[kind] += 1; per[k][kind + '_cc'] += 1; continue
    c[kind] += 1; per[k][kind] += 1
    if kind == 'facing_refused':
        s = re.search(r'phase (\S+) site (\S+)', line); sites[(s.group(1), s.group(2))] += 1
    if kind == 'melee_side_facing':
        r = re.search(r'reason (\S+) for (\S+)', line); side[r.groups()] += 1
    if kind == 'combat_facing_end':
        for f2 in ('packets', 'yields', 'side_facings', 'stationary_ticks'):
            v = re.search(f2 + r' (\d+)', line)
            if v: per[k][f2] += int(v.group(1)); c[f2] += int(v.group(1))
    if kind == 'face_hold_end' and ' strafe 1 ' in line:
        seg.append(int(re.search(r'segments (\d+)', line).group(1)))
print('totals (outside crowd control)', dict(c))
print('crowd_control', dict(cc))
print('facing_refused by (phase,site)', dict(sites))
print('melee_side_facing by (reason,for)', dict(side))
print('strafed casts', len(seg), 'arcs/strafed cast', round(sum(seg)/len(seg), 2) if seg else None)
for k in sorted(per): print(k, dict(per[k]))
