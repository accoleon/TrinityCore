#!/usr/bin/env python3
"""Builds the Coiled Isle creature migration from the cached Wowhead pages (npcs.json: the zone page's creature list).
usage: gen.py <work dir with npcs.json, reach.pkl> <existing-loot.tsv> <out.sql> <report.tsv>"""
import json, math, os, pickle, random, re, sys
W, LOOT, OUT, REP = sys.argv[1:5]
os.chdir(W)
import geo
from parse import page
reach = pickle.load(open('reach.pkl', 'rb')); npcs = {n['id']: n for n in json.load(open('npcs.json'))}
GUID = 99920001
OWNED = {258928, 261372, 261375, 261377, 261732, 261795, 261796, 262353, 262439, 263086, 263127, 265515, 265566, 263357}
SKIP = {'a quest inside the friendly Tokka\'s Landing brings it': {261122, 261124}, 
 'prey': set(range(246438, 246989)) | set(range(253562, 253923)) - {253680, 253694, 253695, 253696, 253697, 253712, 253715, 253716, 253756, 253757, 253760, 253761, 253764, 253765}
         | {246605, 252788, 271689, 261346, 261349, 268430, 268431, 268752, 268753, 268754, 268755},
 'other zones': {239569},
 'quest vision': {253502, 253503, 253504, 253505, 253507, 254389, 253536, 253630, 253563},
 'event': {257947, 258262, 258250, 258344, 258345, 258355, 258356, 258473, 262279, 264851, 264967, 265263, 269526},
 'egg or object': {254653, 257855, 257859, 257919, 259601, 261748, 268969, 268977, 268980, 263858, 265023, 265328, 262739},
 'summoned': {261820, 261864, 270767, 270768, 268973, 268979, 268981}}
SWIM = {257288, 257289, 257299, 257906, 258254, 260257, 263385, 263393, 265331, 265339}
# spell: (kind, spell to cast). V victim, B caster's bolt, S self, R random enemy, H self at low health, P aura it always has
AB = {1238293:'V',1302769:'V',1307116:'V',1302646:'S',1295537:'P',322743:'S',1303496:'V',1290534:'R',1295920:'V',1303103:'V',1295097:'V',
 1307129:'H',358447:'V',1258667:'V',1286056:'H',1301688:'H',163671:'H',1302856:'V',1290643:'S',1307092:'S',258179:'V',167012:'H',
 262145:'V',329308:'V',325386:'B',1292005:'R',1295388:'S',1300038:'B',1302525:'B',427028:'V',1295737:'V',294741:'V',1295396:'V',1232369:'B',
 1302765:'B',1239732:'B',1311494:'B',1247154:'P',1307133:'S',427024:'P',1295274:'V',1307110:'V',1295399:'H',1295741:'P',1300706:'V',444998:'S',
 1300713:'S',1295092:'V',1298212:'S',1297620:'V',1299187:'V',1299188:'S',1291483:'R',1297622:'V',1270895:'P',1291721:'V',444985:'V',1302693:'R',
 1300393:'V',1302841:'V',1302813:'V',1302936:'V',1307138:'R',417737:'B',401361:'V',418119:'V',1297596:'B',1297602:'V',1307091:'S',
 445407:'R',1299966:'V',1284965:'S',1287930:'S',1307088:'V',1299067:'V',1307165:'V',1307124:'V',1309741:'V',1302872:'V',1307194:'V',1283402:'V',472323:'V',
 1298891:'B',1307204:'V',373477:'V',1296013:'V',1297615:'V',1298878:'V',1302778:'S',1307109:'S',1307119:'V',1257504:'V',1266492:'H',443111:'B',
 1257774:'B',1239450:'V',1307143:'R',1307078:'V',443510:'V',445236:'V',1270556:'V',1257104:'V',377900:'V',1307099:'V',1307164:'S',1257609:'V',
 1265527:'V',1295940:'V',1295710:'V',1302843:'V',1307185:'V',470700:'V'}
ALIAS = {1302867: 1302856}
rnd = random.Random(2512)
FLOORS = json.load(open('floors.json')) if os.path.exists('floors.json') else {}
def q(s): return "'" + s.replace("'", "''") + "'"
def world(x, y): return 8600 - y * 8200 / 150, -7300 - x * 82.0

def candidates(x, y):
    """walkable floors at a point: on or over the ground (no tree top), else inside the hill under it; not under deep water"""
    t = geo.terrain(x, y); w = water(x, y); L = [(l[0], (l[2], l[3]) in reach) for l in geo.layers(x, y)]
    L = [(h, r) for h, r in L if not (w is not None and t is not None and w - t > 1.2 and h < w + 1)]
    if t is None: return [h for h, r in L if r]
    return ([h for h, r in L if r and t - 4 < h < t + 170] or [h for h, r in L if abs(h - t) < 3] or [h for h, r in L if r and h <= t - 4])
def water(x, y):
    l = geo.liquid(x, y); return l[0] if l and l[0] > -500 else None
def spot(x, y, swim, zref, slope=1.8):
    """nearest standing place within 10 yd: (x, y, z) or None"""
    for r in (0, 2, 4, 6, 8, 10):
        for k in range(1 if r == 0 else 8):
            a = k * math.pi / 4; px, py = x + r * math.cos(a), y + r * math.sin(a); w = water(px, py); t = geo.terrain(px, py)
            if swim:
                if w is None or t is None or w - t < 4: continue
                return px, py, max(t + 1.5, w - 6), w
            c = candidates(px, py)
            if not c: continue
            z = min(c, key=lambda h: abs(h - zref)) if zref is not None else min(c)
            ring = [candidates(px + 1.5 * math.cos(b), py + 1.5 * math.sin(b)) for b in (0, 1.57, 3.14, 4.71)]
            if any(not n or min(abs(h - z) for h in n) > slope for n in ring): continue
            return px, py, z, w
    return None

DRY = pickle.load(open('dry.pkl', 'rb'))  # the polygons a hunter walks to without crossing slime
GRAVES = [(5939, -12119), (6840, -13103), (4342, -12836), (5212, -11180), (6997, -11058), (5054, -9481)]  # the estimated points of the graveyard file
BIRDS = {258511, 265672, 271067}
def dry(x, y, z):
    n = min(geo.layers(x, y), key=lambda l: abs(l[0] - z), default=None); return bool(n) and abs(n[0] - z) < 4 and (n[2], n[3]) in DRY
def drier(x, y, z):
    for r in range(3, 21, 3):
        for k in range(12):
            a = k * math.pi / 6; s = spot(x + r * math.cos(a), y + r * math.sin(a), False, z)
            if s and abs(s[2] - z) < 12 and dry(*s[:3]): return s
rows, dropped, stats = [], [], []
used = []
for i in sorted(npcs):
    n = npcs[i]
    if i < 235000 or -1 not in (n.get('react') or []): continue
    name = n['displayName']; why = 'owned by another file' if i in OWNED else next((k for k, v in SKIP.items() if i in v), None)
    p = page(i)
    if why or not p: stats.append((i, name, n.get('classification'), 0, 0, why or 'page not read')); continue
    src = sorted({c for a, u, cnt, co in p['map'] if u == 2512 for c in co}); cls = n.get('classification') or 0
    pts = [world(*c) for c in src]
    single = cls in (2, 4) or i in (269765, 270024, 270222) or len(pts) <= 4 and i in {253480, 253756, 253757, 253760, 254469, 255505, 257299, 254641, 258684, 258788, 261139, 261789, 263682, 263683, 263694, 263695, 263696, 263720, 263723, 263377, 265233, 265335, 266109}
    if not pts: stats.append((i, name, cls, 0, 0, 'no point in the zone')); continue
    # one creature seen many times: points closer than the spacing are one spawn
    if len(pts) <= 3 and not p['drops'] and not cls and i != 254641: stats.append((i, name, cls, len(src), 0, 'three places or fewer and never looted: a quest or event brings it')); continue
    space = 25 if cls == 1 else 14
    if single:
        c = (sum(a for a, b in pts) / len(pts), sum(b for a, b in pts) / len(pts)); order = sorted(range(len(pts)), key=lambda k: math.dist(c, pts[k]))
    else: order = range(len(pts))
    zs = [min(candidates(*pt)) for pt in pts if len(candidates(*pt)) == 1]; zmed = None
    kept = []
    for k in order:
        x, y = pts[k]
        if single and kept: break
        if any(math.dist((x, y), g) < 30 for g in GRAVES): dropped.append((i, name, src[k], 'within 30 yd of a graveyard')); continue
        if math.dist((x, y), (5949, -12073)) < 90: dropped.append((i, name, src[k], "in Tokka's Landing, a friendly town")); continue
        if any(math.dist((x, y), (a[0], a[1])) < space for a in kept): continue
        near = [min(candidates(*o)) for o in pts if o != (x, y) and math.dist(o, (x, y)) < 150 and len(candidates(*o)) == 1]
        s = spot(x, y, i in SWIM, sorted(near)[len(near) // 2] if near else None)
        if not s and single: s = spot(x, y, False, None, 4)
        if not s: dropped.append((i, name, src[k], 'no dry level ground within 10 yd' if i not in SWIM else 'no deep water within 10 yd')); continue
        if i not in SWIM and i != 268049 and not dry(*s[:3]):
            s2 = drier(*s[:3])
            if not s2 and i in BIRDS: dropped.append((i, name, src[k], 'a bird over slime or water')); continue
            s = s2 or s
        px, py, pz, w = s; tries = 0
        while any(math.dist((px, py), u[:2]) < 3.5 for u in used) and tries < 12:
            tries += 1; a = tries * 0.9; s2 = spot(s[0] + 4.5 * math.cos(a), s[1] + 4.5 * math.sin(a), i in SWIM, pz)
            if s2: px, py, pz = s2[:3]
        t = geo.terrain(px, py)
        if i not in SWIM and t is not None and abs(t - pz) < 2.5: pz = t  # the navmesh only approximates the ground
        sf = FLOORS.get('%.2f %.2f' % (px, py))  # the server's own surfaces, asked where terrain and navmesh differ
        if sf and i not in SWIM:
            ok = [h for h, room in sf['floors'] if room and abs(h - pz) < 4]
            if not ok: dropped.append((i, name, src[k], 'no server floor within 4 yd of %.1f' % pz)); continue
            pz = min(ok, key=lambda h: abs(h - pz))
        used.append((px, py)); kept.append((px, py, pz, src[k]))
    human = n.get('type') in (7, 6); 
    for px, py, pz, c in kept:
        wander = 0 if single and human else 12 if i in SWIM else (4 if rnd.random() < .5 else 0) if human else 8
        rows.append((GUID + len(rows), i, px, py, pz, rnd.uniform(0, 6.28), 1800 if cls in (2, 4) else 300, wander, name, c))
    stats.append((i, name, cls, len(src), len(kept), ''))
ids = sorted({r[1] for r in rows}); L = ','.join(map(str, ids))
existing = {(int(a), int(b)) for a, b, *_ in (l.split('\t') for l in open(LOOT).read().split('\n')[1:] if l)}
o = open(OUT, 'w'); w = o.write
w("""-- The hostile creatures of The Coiled Isle: spawns, hostility, level, abilities, loot.
-- Positions: Wowhead map points (UiMap 2512) through UiMapAssignment, one spawn per place, on the walkable ground of the navmesh.
-- Estimates: ability timers, orientation, wander distance, respawn times and the immunity to nothing special of the rares.
-- Abilities, average money, drop and skinning shares: Wowhead. A value from no source is marked "estimate".
""".replace(' and the immunity to nothing special of the rares', ''))
NEW = [i for i in ids if i in (261135, 261138, 261139, 261162, 261163, 261169, 261170, 262282, 263377, 266109)]  # not in the creature data
if NEW:
    N = ','.join(map(str, NEW)); T = []; D = []; M = []
    for i in NEW:
        n = npcs[i]; c = n.get('classification') or 0; h = page(i)['html']
        T.append("(%d,%s,%d,%d,1)" % (i, q(n['displayName']), n['type'], c)); D.append("(%d,0,5381,11,%d)" % (i, 5 if c == 1 else 1))
        m = re.search(r'"id":"models".{0,120}?"data":(\[.*?\])', h)
        mod = [d['npcmodel'] for d in json.loads(m[1])] if m else [int(re.search(r'dataset\.displayId = (\d+)', h)[1])]
        M += ["(%d,%d,%d,1,1)" % (i, k, d) for k, d in enumerate(mod[:8])]
    w("-- Creatures the data does not have: name, type, rank and display from Wowhead; the health modifiers (elite 5, else 1) are estimates\n")
    w("DELETE FROM `creature_template` WHERE `entry` IN (%s);\nINSERT INTO `creature_template` (`entry`,`name`,`type`,`Classification`,`unit_class`) VALUES\n%s;\n" % (N, ',\n'.join(T)))
    w("DELETE FROM `creature_template_difficulty` WHERE `Entry` IN (%s);\nINSERT INTO `creature_template_difficulty` (`Entry`,`DifficultyID`,`ContentTuningID`,`HealthScalingExpansion`,`HealthModifier`) VALUES\n%s;\n" % (N, ',\n'.join(D)))
    w("DELETE FROM `creature_template_model` WHERE `CreatureID` IN (%s);\nINSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`) VALUES\n%s;\n\n" % (N, ',\n'.join(M)))
w(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'quest-item-rows.sql')).read() + '\n')
w("UPDATE `creature_template` SET `faction` = 14 WHERE `entry` IN (%s);\n" % L)
for c, t in ((1, 'elite'), (2, 'rare elite'), (4, 'rare')):
    e = [i for i in ids if (npcs[i].get('classification') or 0) == c]
    if e: w("UPDATE `creature_template` SET `Classification` = %d WHERE `entry` IN (%s); -- %s\n" % (c, ','.join(map(str, e)), t))
e = [i for i in ids if npcs[i].get('classification') is None]
if e: w("UPDATE `creature_template` SET `Classification` = 6 WHERE `entry` IN (%s); -- minor creatures, no rank on Wowhead\n" % ','.join(map(str, e)))
w("-- 5381 is the ContentTuning of the zone (AreaTable 16365)\nUPDATE `creature_template_difficulty` SET `ContentTuningID` = 5381 WHERE `DifficultyID` = 0 AND `Entry` IN (%s);\n" % L)

w("-- Swimmers: 0x10000000 can swim, 0x40000 keeps the fish in the water\n")
w("UPDATE `creature_template_difficulty` SET `StaticFlags1` = `StaticFlags1` | 268435456 WHERE `DifficultyID` = 0 AND `Entry` IN (%s);\n" % ','.join(map(str, sorted(SWIM & set(ids)))))
w("UPDATE `creature_template_difficulty` SET `StaticFlags1` = `StaticFlags1` | 262144 WHERE `DifficultyID` = 0 AND `Entry` IN (257288,257289,263385,263393,265331,265339);\n")
w("\nDELETE FROM `creature` WHERE `guid` BETWEEN %d AND %d;\n" % (GUID, GUID + 2999))
w("INSERT INTO `creature` (`guid`,`id`,`map`,`spawnDifficulties`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`MovementType`,`VerifiedBuild`) VALUES\n")
w(',\n'.join("(%d,%d,0,'0',%.2f,%.2f,%.2f,%.2f,%d,%d,%d,0)" % (g, i, x, y, z, a, rs, wd, wd > 0) for g, i, x, y, z, a, rs, wd, nm, c in rows) + ';\n')

sm, au, nab = [], [], 0
for i in ids:
    seen = []; name = npcs[i]['displayName']
    for a in page(i)['ab']:
        s = ALIAS.get(a['id'], a['id'])
        if s in AB and s not in [x[0] for x in seen]: seen.append((s, AB[s], a['name']))
    if not seen: nab += 1
    pa = [str(s) for s, k, _ in seen if k == 'P']
    if pa: au.append((i, ' '.join(pa)))
    k2 = 0
    for s, k, an in [x for x in seen if x[1] != 'P']:
        ev, tg, fl = 0, 2, 4096
        if k == 'B': tm = (500, 1500, 4000, 6000) if not any(x[1] == 'V' for x in seen) else (1000, 2000, 6000, 8000); fl |= 64
        elif k == 'H': tm = (0, 40, 30000, 40000); ev = 2; tg = 1; fl = 0
        else:
            d = 4000 + 4000 * k2; tm = (d, d + 3000, 13000 + 3000 * k2, 18000 + 3000 * k2); tg = {'V': 2, 'S': 1, 'R': 5}[k]
        if s == 1307133: tm = (6000, 9000, 40000, 50000)
        sm.append("(%d,0,%d,0,'',%d,0,100,0,%d,%d,%d,%d,11,%d,%d,0,0,0,0,%d,%d,0,0,0,0,%s)" % (
            i, k2, ev, *tm, s, fl, tg, 40 if tg == 5 else 0, q("%s - %s - Cast '%s'" % (name, 'In Combat' if ev == 0 else 'Between 0-40% Health', an))))
        k2 += 1
sid = sorted({int(x[1:x.index(',')]) for x in sm})
w("\n-- Abilities; the timers are estimates\nUPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` IN (%s);\n" % ','.join(map(str, sid)))
w("DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` IN (%s);\n" % ','.join(map(str, sid)))
w("INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`Difficulties`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`action_param5`,`action_param6`,`target_type`,`target_param1`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`) VALUES\n" + ',\n'.join(sm) + ';\n')
w("\n-- Auras a creature always has\nDELETE FROM `creature_template_addon` WHERE `entry` IN (%s);\nINSERT INTO `creature_template_addon` (`entry`,`auras`) VALUES\n%s;\n" % (
    ','.join(str(i) for i, _ in au), ',\n'.join("(%d,'%s')" % a for a in au)))

lt, sk, money = [], [], []
for i in ids:
    p = page(i); name = npcs[i]['displayName']
    for d in p['drops']:
        c, of = d.get('count', 0), d.get('outof') or 1
        if not isinstance(c, (int, float)) or c <= 2 or of < 50 or d.get('classs') == 12 or (i, d['id']) in existing: continue
        pc = 100.0 * c / of
        if pc < 0.25: continue
        a, b = (d.get('stack') or [1, 1])[:2]
        lt.append((i, d['id'], min(100, pc), a, min(b, 255), name + ' - ' + d['name']))
    h = p['html']; m = re.search(r"id: 'skinning'", h)
    if m:
        s = h[m.start():h.find('new Listview', m.start())] if h.find('new Listview', m.start()) > 0 else h[m.start():]
        for part in re.split(r'(?=\{"classs")', s)[1:]:
            a = re.search(r'"id":(\d+)', part); c = re.search(r'\bcount:(\d+)', part); t = re.search(r'stack:\[(\d+),(\d+)\]', part); of = re.search(r'outof:(\d+)', part); nm = re.search(r'"displayName":"([^"]*)"', part)
            if a and c and of and int(of[1]) >= 30 and 100 * int(c[1]) / int(of[1]) >= 0.5:
                sk.append((i, int(a[1]), min(100, 100 * int(c[1]) / int(of[1])), int(t[1]) if t else 1, max(int(t[1]) if t else 1, min(int(t[2]) if t else 1, 5)), name + ' - ' + nm[1]))
    m = re.search(r'\[money=(\d+)\]', h)
    if m and int(m[1]) > 0: money.append((i, int(m[1])))
w("\n-- Loot: the shares counted on Wowhead from 0.25 %; quest items stay in the rows that exist\n")
E = lambda t: ','.join(str(e) for e in sorted({x[0] for x in t}))
def loot(tab, t):
    w("DELETE FROM `%s` WHERE `Entry` IN (%s) AND `QuestRequired` = 0 AND `Item` IN (%s);\n" % (tab, E(t), ','.join(map(str, sorted({x[1] for x in t})))))
    w("INSERT INTO `%s` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES\n" % tab)
    w(',\n'.join("(%d,0,%d,%.4g,0,1,0,%d,%d,%s)" % (*x[:5], q(x[5])) for x in t) + ';\n')
loot('creature_loot_template', lt)
w("UPDATE `creature_template_difficulty` SET `LootID` = `Entry` WHERE `DifficultyID` = 0 AND `Entry` IN (%s);\n" % E(lt))
if sk:
    loot('skinning_loot_template', sk)
    w("UPDATE `creature_template_difficulty` SET `SkinLootID` = `Entry` WHERE `DifficultyID` = 0 AND `Entry` IN (%s);\n" % E(sk))
w("-- Money: 20 % around the average\n" + ''.join("UPDATE `creature_template_difficulty` SET `GoldMin` = %d, `GoldMax` = %d WHERE `DifficultyID` = 0 AND `Entry` = %d;\n" % (m * .8, m * 1.2, i) for i, m in money))
o.close()
with open(REP, 'w') as f:
    f.write('entry\tname\tclassification\twowhead points\tspawns\tnote\n' + ''.join('\t'.join(map(str, s)) + '\n' for s in stats))
    f.write('\n-- points without a spawn\n' + ''.join('\t'.join(map(str, d)) + '\n' for d in dropped))
json.dump(rows, open('rows.json', 'w'))
print(len(ids), 'creatures', len(rows), 'spawns', len(sm), 'abilities', 'no ability:', nab, 'loot', len(lt), 'skin', len(sk), 'money', len(money), 'dropped points', len(dropped))
