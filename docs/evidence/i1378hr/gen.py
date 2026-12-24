#!/usr/bin/env python3
"""Builds the Harandar creature file from the zone page's creature list, the cached creature pages and the world data.
usage: gen.py <work dir> <out.sql> <report.tsv>
The work dir holds npcs.json, reach.pkl, kinds.json, areas.txt and the database reads existing.tsv (spawns), state.tsv
(templates), existing-loot.tsv and hubs.tsv (innkeepers, flight masters, quest givers)."""
import collections, glob, json, math, os, pickle, random, re, sys
W, OUT, REP = sys.argv[1:4]
TREE = os.path.realpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../..'))
OUT, REP = os.path.realpath(OUT), os.path.realpath(REP)
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
os.chdir(W)
import geo
from parse import page
# UiMap -> world rectangle of its UiMapAssignment row: (x max, x min, y max, y min)
UIMAPS = {2413: (2527.083, -2520.833, 3579.167, -3993.75), 2480: (2527.083, -2520.833, 3579.167, -3993.75), 2576: (170.0, -450.0, 140.0, -790.0)}
GUID, GUID_END = 99960001, 99969999
NEW_CT = 3087  # the ContentTuning of the zone (AreaTable 15355)
reach = pickle.load(open('reach.pkl', 'rb'))
npcs = {n['id']: n for n in json.load(open('npcs.json'))}
kinds = {int(k): v for k, v in json.load(open('kinds.json')).items()}
AREAS = {int(x) for x in open('areas.txt').read().split()}
def tsv(f): return [l.split('\t') for l in open(f).read().split('\n')[1:] if l]
existing = collections.defaultdict(list)
for r in tsv('existing.tsv'):
    existing[int(r[1])].append((float(r[2]), float(r[3]), float(r[4]), int(r[6])))
COL = 'entry faction npcflag ai script cls ct loot skin gold smart plain_loot addon model talk'.split()
state = {int(r[0]): dict(zip(COL, r)) for r in tsv('state.tsv')}
has_loot = {(int(a), int(b)) for a, b in tsv('existing-loot.tsv')}
hubs = [(float(r[0]), float(r[1])) for r in tsv('hubs.tsv')]
FRIENDS = [(p[0], p[1]) for v in existing.values() for p in v if p[3] not in (14, 16, 7, 190)]
GRAVES = [(-24.1,-1049.9), (-601.5,-1085.5), (-914.9,-1988.1), (-185,-1762.4), (1063.8,-1233.3), (1017.7,-97.8), (1291.1,657.9), (-7.3,710.4), (-558.4,1037.9), (-1348.6,1431.5), (-1073.2,185.1), (-440.6,116.3)]
# Prey targets, ambushers, torments and helpers
NOT = set(range(246438, 246989)) | set(range(247333, 247371)) | set(range(253562, 253924)) | {246605, 252788, 261346, 261349, 261795, 261796, 266160, 266161, 268752, 268754, 268755, 268756, 268758, 271689}
# placed by the quest files of the zone, or belonging to the quests 86864 to 86866
PLACED = {237605, 237606, 237658, 237681, 237684, 241646}
QUEST = {237234, 237284, 237295, 237325, 237356, 237393, 237860, 240404, 240407, 241045, 255056}
ROOF = 1800  # the walkable surfaces above it are the top of the cavern
rnd = random.Random(2413)
FLOORS = json.load(open('floors.json')) if os.path.exists('floors.json') else {}
def q(s): return "'" + s.replace("'", "''") + "'"
def world(u, x, y):
    x1, x0, y1, y0 = UIMAPS[u]; return x1 - y * (x1 - x0) / 100, y1 - x * (y1 - y0) / 100
def harmful(x, y, z):
    """in magma or slime"""
    l = geo.liquid(x, y); return bool(l and l[1] & 12 and l[0] > z - 0.5)
def water(x, y):
    l = geo.liquid(x, y); return l[0] if l and l[0] > -500 else None
def candidates(x, y):
    """walkable floors at a point: reachable, under the cavern roof, not under deep water; floors within 3 yd count once"""
    t = geo.terrain(x, y); w = water(x, y); out = []
    for l in geo.layers(x, y):
        h = l[0]
        if h > ROOF or (l[2], l[3]) not in reach: continue
        if w is not None and t is not None and w - t > 1.2 and h < w + 1: continue
        if not out or out[-1] - h > 3: out.append(h)
    return out
def pick(c, zref):
    """the floor of a point, or None where it stays unclear"""
    if len(c) == 1: return c[0]
    if zref is None: return None
    d = sorted(c, key=lambda h: abs(h - zref))
    return d[0] if abs(d[0] - zref) < 25 and abs(d[1] - zref) - abs(d[0] - zref) > 10 else None
def median(v): return sorted(v)[len(v) // 2] if v else None
def floor_ref(x, y, own, pts):
    """the height the neighbours stand at: the creature's standing spawns, its points with one floor, then any standing spawn"""
    return (median([z for a, b, z, f in own if math.dist((x, y), (a, b)) < 200])
            or median([c[0] for c in (candidates(*o) for o in pts if math.dist(o, (x, y)) < 150) if len(c) == 1])
            or median([z for v in existing.values() for a, b, z, f in v if math.dist((x, y), (a, b)) < 80]))
def spot(x, y, swim, zref, slope=1.8):
    """nearest standing place within 10 yd: (x, y, z, water), 'unclear' where the floor is not known, or None"""
    unclear = False
    for r in (0, 2, 4, 6, 8, 10):
        for k in range(1 if r == 0 else 8):
            a = k * math.pi / 4; px, py = x + r * math.cos(a), y + r * math.sin(a); w = water(px, py); t = geo.terrain(px, py)
            if swim:
                if w is None or t is None or w - t < 4: continue
                return px, py, max(t + 1.5, w - 6), w
            c = candidates(px, py)
            if not c: continue
            z = pick(c, zref)
            if z is None: unclear = True; continue
            ring = [candidates(px + 1.5 * math.cos(b), py + 1.5 * math.sin(b)) for b in (0, 1.57, 3.14, 4.71)]
            if any(not n or min(abs(h - z) for h in n) > slope for n in ring): continue
            return px, py, z, w
    return 'unclear' if unclear else None
def deep(x, y):
    w = water(x, y); t = geo.terrain(x, y); return w is not None and t is not None and w - t > 4

# every hostile spawn that stands: a new one does not stack onto it
grid = collections.defaultdict(list)
def near(x, y, r):
    for i in range(int((x - r) // 32), int((x + r) // 32) + 1):
        for j in range(int((y - r) // 32), int((y + r) // 32) + 1):
            for p in grid[(i, j)]:
                if math.dist((x, y), p) < r: return True
    return False
def add(x, y): grid[(int(x // 32), int(y // 32))].append((x, y))
for v in existing.values():
    for x, y, z, f in v:
        if f in (14, 16, 7, 190): add(x, y)
rows, dropped, stats, swimmers = [], [], [], set()
for i in sorted(npcs):
    n = npcs[i]
    if i < 235000 or n.get('react') != [-1, -1]: continue
    name = n['displayName']; cls = n.get('classification') or 0
    s = state.get(i)
    mine = existing.get(i, [])
    why = ('a Prey target, ambusher, torment or event brings it' if i in NOT else
           'the quest files of the zone place it' if i in PLACED else
           'belongs to the quests 86864 to 86866' if i in QUEST else
           'summoned or a corpse' if i in (261820, 257205) or name.startswith(('Summoned ', 'Dead ', 'Slain ')) else
           'a Prey torment or an invasion event brings it' if i in (248365, 253561) or name.startswith(('Infiltrating ', 'Domanaar ', 'Void Remnant', 'Voidscar Matter')) else
           'a boss' if cls == 3 or n.get('boss') or n.get('minlevel') == 9999 else
           'a rare' if cls in (2, 4) else
           'a talker' if s and (int(s['npcflag']) or int(s['talk'])) else
           'friendly or neutral in the world data' if s and int(s['faction']) not in (0, 35, 14, 16) else
           'scripted by another file' if s and (s['script'] or int(s['smart']) and mine) else None)
    p = None if why else page(i)
    if why or not p: stats.append((i, name, cls, 0, len(mine), 0, why or 'page not read')); continue
    if not p['drops']: stats.append((i, name, cls, 0, len(mine), 0, 'never looted on Wowhead: a scripted, event or staged creature')); continue
    if n.get('type') == 8 or n.get('maxlevel') == 10: stats.append((i, name, cls, 0, len(mine), 0, 'a critter or of the starting area')); continue
    src = sorted({(u, *c) for a, u, cnt, co in p['map'] if u in UIMAPS for c in co})
    pts = [world(*c) for c in src]
    if not pts: stats.append((i, name, cls, 0, len(mine), 0, 'no point in the zone')); continue
    if len(pts) <= 3 and not p['drops']: stats.append((i, name, cls, len(src), len(mine), 0, 'three places or fewer and never looted: a quest or event brings it')); continue
    if n.get('minlevel') is None and not p['drops']: stats.append((i, name, cls, len(src), len(mine), 0, 'no level and never looted on Wowhead: summoned')); continue
    swim = 'Shark' in name or sum(deep(*pt) for pt in pts) > 0.7 * len(pts)
    if cls == 1 and len(pts) <= 4: stats.append((i, name, cls, len(src), len(mine), 0, 'named elite at four places or fewer: a world quest or event target')); continue
    single = False
    order = range(len(pts))
    if single:
        c = (sum(a for a, b in pts) / len(pts), sum(b for a, b in pts) / len(pts)); order = sorted(order, key=lambda k: math.dist(c, pts[k]))
    space = 25 if cls == 1 else 14
    kept, covered = [], 0
    for k in order:
        x, y = pts[k]
        if single and kept: break
        if any(math.dist((x, y), (a[0], a[1])) < 25 for a in mine): covered += 1; continue
        if any(math.dist((x, y), (a[0], a[1])) < space for a in kept) or near(x, y, 8): continue
        if geo.area(x, y) not in AREAS: dropped.append((i, name, src[k], 'outside the zone')); continue
        if any(math.dist((x, y), g) < 30 for g in GRAVES): dropped.append((i, name, src[k], 'within 30 yd of a graveyard')); continue
        if any(math.dist((x, y), h) < 30 for h in hubs): dropped.append((i, name, src[k], 'within 30 yd of an innkeeper, flight master or quest giver')); continue
        if sum(math.dist((x, y), f) < 30 for f in FRIENDS) >= 4: dropped.append((i, name, src[k], 'among friendly creatures')); continue
        zref = floor_ref(x, y, mine, pts)
        s_ = spot(x, y, swim, zref)
        if s_ == 'unclear': dropped.append((i, name, src[k], 'floor unclear: %s' % [round(h) for h in candidates(x, y)])); continue
        if not s_: dropped.append((i, name, src[k], 'no deep water within 10 yd' if swim else 'no reachable level ground within 10 yd')); continue
        px, py, pz, w = s_
        t = geo.terrain(px, py)
        if not swim and t is not None and abs(t - pz) < 2.5: pz = t  # the navmesh only approximates the ground
        sf = FLOORS.get('%.2f %.2f' % (px, py))  # the server's own surfaces
        if sf and not swim:
            ok = [h for h, room in sf['floors'] if room and abs(h - pz) < 4]
            if not ok: dropped.append((i, name, src[k], 'no server floor within 4 yd of %.1f' % pz)); continue
            pz = min(ok, key=lambda h: abs(h - pz))
        if t is not None and pz - t > 8 and (zref is None or abs(zref - pz) > 10): dropped.append((i, name, src[k], 'floor unclear: %.0f, the ground at %.0f and no neighbour beside it' % (pz, t))); continue
        if harmful(px, py, pz): dropped.append((i, name, src[k], 'in magma or slime')); continue
        if any(math.dist((px, py), g) < 30 for g in GRAVES) or any(math.dist((px, py), h) < 30 for h in hubs): continue
        add(px, py); kept.append((px, py, pz, src[k]))
    if swim and kept: swimmers.add(i)
    human = n.get('type') in (7, 6)
    for px, py, pz, c in kept:
        wander = 0 if single and human else 12 if swim else (4 if rnd.random() < .5 else 0) if human else 8
        rows.append((GUID + len(rows), i, px, py, pz, rnd.uniform(0, 6.28), 300, wander, name, c))
    stats.append((i, name, cls, len(src), len(mine), len(kept), 'swimmer' if swim else ''))
assert GUID + len(rows) < GUID_END

# A difficulty row another file of the fork writes keeps that owner: its tuple is edited there.
INSERT = re.compile(r'INSERT INTO `creature_template_difficulty` \(([^)]*)\) VALUES\s*(.*?);[ \t]*$', re.S | re.M)
OWNERS = {}
for f in sorted(glob.glob(TREE + '/sql/updates/world/bots/*.sql')):
    if os.path.realpath(f) == OUT: continue
    for m in INSERT.finditer(open(f).read()):
        for t in re.findall(r'^\s*\((\d+),\s*0,', m[2].replace('),(', '),\n('), re.M): OWNERS[int(t)] = f
patch = collections.defaultdict(dict)  # entry -> column -> value
def setd(col, entries, value):
    """entries of another file go to the patch; the rest are returned for an UPDATE here"""
    for i in entries:
        if i in OWNERS: patch[i][col] = value(i) if callable(value) else value
    return [i for i in entries if i not in OWNERS]

# kill targets whose faction and level scaling another file writes in an UPDATE
ZERO = {int(x) for m in re.finditer(r'^UPDATE `creature_template(?:_difficulty)?` SET `(?:faction` = 14|ContentTuningID` = 3321) WHERE `(?:entry|Entry)` IN \(([^)]*)\)', open(TREE + '/sql/updates/world/bots/bots_2_data_creature_faction_zero.sql').read(), re.M) for x in m[1].split(',')}
new_ids = sorted({r[1] for r in rows})
# the creatures whose data is completed: the ones spawned here
ids = new_ids
L = lambda t: ','.join(map(str, t))
CLS = {i: npcs[i].get('classification') for i in ids}
o = open(OUT, 'w'); w = o.write
w("""-- The hostile creatures of Harandar: spawns, hostility, level, abilities, loot.
-- Positions: Wowhead map points (UiMaps 2413 and 2576) through UiMapAssignment, one spawn per place where no spawn of the creature stands within 25 yd, on the walkable ground of the navmesh.
-- Estimates: ability timers, orientation, wander distance, respawn times.
-- Abilities, average money, drop and skinning shares: Wowhead. A value from no source is marked "estimate".
""")
missing = [i for i in ids if i not in state]
if missing:
    T, D, M = [], [], []
    for i in missing:
        n = npcs[i]; c = n.get('classification') or 0; h = page(i)['html']
        T.append("(%d,%s,14,%d,%d,1)" % (i, q(n['displayName']), n['type'], c)); D.append("(%d,0,%d,11,%d)" % (i, NEW_CT, 5 if c else 1))
        m = re.search(r'"id":"models".{0,120}?"data":(\[.*?\])', h)
        mod = [d['npcmodel'] for d in json.loads(m[1])] if m else [int(x) for x in re.findall(r'dataset\.displayId = (\d+)', h)[:1]]
        M += ["(%d,%d,%d,1,1)" % (i, k, d) for k, d in enumerate(mod[:8])]
    w("\n-- Creatures the data does not have: name, type, rank and display from Wowhead; the health modifiers (ranked 5, else 1) are estimates\n")
    w("DELETE FROM `creature_template` WHERE `entry` IN (%s);\nINSERT INTO `creature_template` (`entry`,`name`,`faction`,`type`,`Classification`,`unit_class`) VALUES\n%s;\n" % (L(missing), ',\n'.join(T)))
    w("DELETE FROM `creature_template_difficulty` WHERE `Entry` IN (%s);\nINSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`) VALUES\n%s;\n" % (L(missing), ',\n'.join(D)))
    w("DELETE FROM `creature_template_model` WHERE `CreatureID` IN (%s);\nINSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`) VALUES\n%s;\n" % (L(missing), ',\n'.join(M)))
known = [i for i in ids if i in state]
fac = [i for i in known if int(state[i]['faction']) in (35, 0) and i not in ZERO]
if fac: w("\n-- Hostile on Wowhead\nUPDATE `creature_template` SET `faction` = 14 WHERE `entry` IN (%s);\n" % L(fac))
nod = [i for i in known if int(state[i]['ct']) == -1]
noct = [i for i in known if int(state[i]['ct']) == 0]
if nod: w("INSERT IGNORE INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`HealthScalingExpansion`,`HealthModifier`) VALUES %s;\n" % ','.join("(%d,0,11,%d)" % (i, 5 if CLS[i] else 1) for i in nod))
for ct, pick in ((NEW_CT, lambda i: True),):
    e = setd('ContentTuningID', [i for i in noct + nod if pick(i) and i not in ZERO], ct)
    if e: w("-- %d is the level scaling of the zone's %s\nUPDATE `creature_template_difficulty` SET `ContentTuningID` = %d, `HealthScalingExpansion` = 11 WHERE `DifficultyID` = 0 AND `Entry` IN (%s);\n" % (ct, 'creatures', ct, L(e)))
for c, t in ((1, 'elite'), (2, 'rare elite'), (4, 'rare')):
    e = [i for i in fac if CLS[i] == c and int(state[i]['cls']) != c]
    if e: w("UPDATE `creature_template` SET `Classification` = %d WHERE `entry` IN (%s); -- %s\n" % (c, L(e), t))
sw = setd('StaticFlags1', sorted(swimmers), 268435456)
if sw: w("-- Swimmers: 0x10000000 can swim\nUPDATE `creature_template_difficulty` SET `StaticFlags1` = `StaticFlags1` | 268435456 WHERE `DifficultyID` = 0 AND `Entry` IN (%s);\n" % L(sw))
w("\nDELETE FROM `creature` WHERE `guid` BETWEEN %d AND %d;\n" % (GUID, GUID_END))
w("INSERT INTO `creature` (`guid`,`id`,`map`,`spawnDifficulties`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`MovementType`,`VerifiedBuild`) VALUES\n")
w(',\n'.join("(%d,%d,2694,'0',%.2f,%.2f,%.2f,%.2f,%d,%d,%d,0)" % (g, i, x, y, z, a, rs, wd, wd > 0) for g, i, x, y, z, a, rs, wd, nm, c in rows) + ';\n')

sm, noab = [], []
for i in ids:
    s = state.get(i)
    if s and (s['script'] or int(s['smart']) or s['ai'] not in ('', 'SmartAI')): continue
    name = npcs[i]['displayName']; seen = []
    for a in page(i)['ab']:
        k = kinds.get(a.get('id'))
        if k and a['id'] not in [x[0] for x in seen]: seen.append((a['id'], k[0], k[1]))
    seen = seen[:3]
    if not seen: noab.append(i)
    k2 = 0
    for sp, k, an in seen:
        ev, tg, fl = 0, 2, 4096
        if k == 'B': tm = (500, 1500, 4000, 6000) if not any(x[1] == 'V' for x in seen) else (1000, 2000, 6000, 8000); fl |= 64
        elif k == 'H': tm = (0, 40, 30000, 40000); ev = 2; tg = 1; fl = 0
        else:
            d = 4000 + 4000 * k2; tm = (d, d + 3000, 13000 + 3000 * k2, 18000 + 3000 * k2); tg = {'V': 2, 'S': 1}[k]
        sm.append("(%d,0,%d,0,'',%d,0,100,0,%d,%d,%d,%d,11,%d,%d,0,0,0,0,%d,0,0,0,0,0,%s)" % (
            i, k2, ev, *tm, sp, fl, tg, q("%s - %s - Cast '%s'" % (name, 'In Combat' if ev == 0 else 'Between 0-40% Health', an))))
        k2 += 1
sid = sorted({int(x[1:x.index(',')]) for x in sm})
w("\n-- Abilities; the timers are estimates\nUPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` IN (%s);\n" % L(sid))
w("DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` IN (%s);\n" % L(sid))
w("INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`Difficulties`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`action_param5`,`action_param6`,`target_type`,`target_param1`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`) VALUES\n" + ',\n'.join(sm) + ';\n')

lt, sk, money = [], [], []
for i in ids:
    p = page(i); name = npcs[i]['displayName']; s = state.get(i, {})
    if not int(s.get('plain_loot', 0)) and int(s.get('loot', 0)) in (0, i):
        for d in p['drops']:
            c, of = d.get('count', 0), d.get('outof') or 1
            if not isinstance(c, (int, float)) or c <= 2 or of < 50 or d.get('classs') == 12 or (i, d['id']) in has_loot: continue
            pc = 100.0 * c / of
            if pc < 0.25: continue
            a, b = (d.get('stack') or [1, 1])[:2]
            lt.append((i, d['id'], min(100, pc), a, max(a, min(b, 255)), name + ' - ' + d['name']))
    h = p['html']; m = re.search(r"id: 'skinning'", h)
    if m and not int(s.get('skin', 0)):
        end = h.find('new Listview', m.start()); sec = h[m.start():end] if end > 0 else h[m.start():]
        for part in re.split(r'(?=\{"classs")', sec)[1:]:
            a = re.search(r'"id":(\d+)', part); c = re.search(r'\bcount:(\d+)', part); t = re.search(r'stack:\[(\d+),(\d+)\]', part); of = re.search(r'outof:(\d+)', part); nm = re.search(r'"displayName":"([^"]*)"', part)
            if a and c and of and nm and int(of[1]) >= 30 and 100 * int(c[1]) / int(of[1]) >= 0.5:
                lo = int(t[1]) if t else 1
                sk.append((i, int(a[1]), min(100, 100 * int(c[1]) / int(of[1])), lo, max(lo, min(int(t[2]) if t else 1, 5)), name + ' - ' + nm[1]))
    m = re.search(r'\[money=(\d+)\]', h)
    if m and int(m[1]) > 0 and not int(s.get('gold', 0)): money.append((i, int(m[1])))
# loot of an entry whose whole table the quest item file writes is written there
LW = TREE + '/sql/updates/world/bots/bots_2_data_lw_quest_item_creature_loot.sql'
lwtext = open(LW).read()
LWE = {int(x) for m in re.finditer(r'^DELETE FROM `creature_loot_template` WHERE `Entry` IN \(([^)]*)\)', lwtext, re.M) for x in m[1].split(',')}
moved = [x for x in lt if x[0] in LWE]
mine_lt = [x for x in lt if x[0] not in LWE]
w("\n-- Loot: the shares counted on Wowhead from 0.25 %; quest items stay in the rows that exist\n")
def loot(tab, t):
    e = L(sorted({x[0] for x in t}))
    w("DELETE FROM `%s` WHERE (`Entry`, `Item`) IN (%s);\n" % (tab, ', '.join('(%d, %d)' % x[:2] for x in t)))
    w("INSERT IGNORE INTO `%s` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES\n" % tab)
    w(',\n'.join("(%d,0,%d,%.4g,0,1,0,%d,%d,%s)" % (*x[:5], q(x[5])) for x in t) + ';\n')
    return e
for tab, col, t in (('creature_loot_template', 'LootID', lt), ('skinning_loot_template', 'SkinLootID', sk)):
    if not t: continue
    own = mine_lt if tab == 'creature_loot_template' else t
    if own: loot(tab, own)
    e = setd(col, sorted({x[0] for x in t}), lambda i: i)
    if e: w("UPDATE `creature_template_difficulty` SET `%s` = `Entry` WHERE `DifficultyID` = 0 AND `Entry` IN (%s);\n" % (col, L(e)))
for i, m in money:
    if i in OWNERS: patch[i].update(GoldMin=int(m * .8), GoldMax=int(m * 1.2))
w("-- Money: 20 % around the average\n" + ''.join("UPDATE `creature_template_difficulty` SET `GoldMin` = %d, `GoldMax` = %d WHERE `DifficultyID` = 0 AND `Entry` = %d;\n" % (m * .8, m * 1.2, i) for i, m in money if i not in OWNERS))

# the rows of other files, edited where they are
if moved:
    head = lwtext.index('INSERT INTO `creature_loot_template`')
    end = re.compile(r';[ \t]*$', re.M).search(lwtext, head).start()
    add = ''.join(",\n(%d, 0, %d, %.4g, 0, 0, %d, %d, %s)" % (x[0], x[1], x[2], x[3], x[4], q(x[5])) for x in moved)
    open(LW, 'w').write(lwtext[:end] + add + lwtext[end:])
for f in sorted({OWNERS[i] for i in patch}):
    def edit(m):
        cols = [c.strip(' `\n') for c in m[1].split(',')]
        new = [c for c in sorted({c for i in patch if OWNERS[i] == f for c in patch[i]}) if c not in cols]
        def row(t):
            v = t.split(',')
            e = int(v[0])
            if OWNERS.get(e) != f: return t
            v += [' 0'] * len(new)
            for c, val in patch.get(e, {}).items():
                k = (cols + new).index(c)
                v[k] = ' %d' % (int(v[k]) | val) if c == 'StaticFlags1' else ' %d' % val
            return ','.join(v)
        def insert(cs, ts):
            return 'INSERT INTO `creature_template_difficulty` (%s) VALUES\n%s;' % (', '.join('`%s`' % c for c in cs), ',\n'.join('(%s)' % t for t in ts))
        tuples = re.findall(r'\(([^()]*)\)', m[2])
        if not any(OWNERS.get(int(t.split(',')[0])) == f and int(t.split(',')[0]) in patch for t in tuples): return m[0]
        if not new:
            return re.sub(r'\(([^()]*)\)', lambda x: '(%s)' % row(x[1]), m[0].split('VALUES', 1)[1]).join([m[0].split('VALUES', 1)[0] + 'VALUES', ''])
        # rows that need more columns get their own statement
        mine = [t for t in tuples if OWNERS.get(int(t.split(',')[0])) == f and int(t.split(',')[0]) in patch]
        rest = [t for t in tuples if t not in mine]
        return (insert(cols, rest) + '\n' if rest else '') + insert(cols + new, [row(t) for t in mine])
    text = open(f).read(); open(f, 'w').write(INSERT.sub(edit, text))
# a creature whose faction this file sets leaves the file that gave it the friendly one
zero = TREE + '/sql/updates/world/bots/bots_2_data_creature_faction_zero.sql'
def drop(m):
    keep = [x for x in re.findall(r'\d+', m[2]) if int(x) not in set(fac)]
    return m[1] + ', '.join(keep) + ')'
kc = TREE + '/sql/updates/world/bots/bots_2_data_creature_template_kill_credit_fill.sql'
def split(m):
    ids_ = [int(x) for x in re.findall(r'\d+', m[2])]
    hit = [x for x in ids_ if x in set(fac)]
    if not hit: return m[0]
    out = 'UPDATE `creature_template` SET %s WHERE `entry` IN (%s);' % (m[1], L(hit))
    rest = [x for x in ids_ if x not in hit]
    return out + ('\nUPDATE `creature_template` SET %s, `faction`=35 WHERE `entry` IN (%s);' % (m[1], L(rest)) if rest else '')
text = open(kc).read()
open(kc, 'w').write(re.sub(r'^UPDATE `creature_template` SET (`KillCredit1`=\d+), `faction`=35 WHERE `entry`(?: IN \(|=)([\d, ]+)\)?;', split, text, flags=re.M))
text = open(zero).read()
open(zero, 'w').write(re.sub(r'(^UPDATE `creature_template` SET `faction`=35 WHERE `entry` IN \()([^)]*)\)', drop, text, flags=re.M))

o.close()
with open(REP, 'w') as f:
    f.write('entry\tname\tclassification\twowhead points\texisting spawns\tadded spawns\tnote\n' + ''.join('\t'.join(map(str, s)) + '\n' for s in stats))
    f.write('\n-- points without a spawn\n' + ''.join('\t'.join(map(str, d)) + '\n' for d in dropped))
json.dump(rows, open('rows.json', 'w'))
print(len(ids), 'creatures completed,', len(new_ids), 'spawned,', len(rows), 'spawns,', len(missing), 'new templates,', len(fac), 'made hostile,', len(sid), 'with abilities', len(sm), ', no ability', len(noab), ', loot', len({x[0] for x in lt}), 'skin', len({x[0] for x in sk}), 'money', len(money), 'dropped points', len(dropped), 'loot rows in the quest item file', len(moved), 'rows edited in', len({OWNERS[i] for i in patch}), 'files', collections.Counter(d[3] for d in dropped))
