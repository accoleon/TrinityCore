# usage: python3 -I passive-census.py  (reads data/dbc/enUS through dev-tools/wowdb2)
# Offline passive-aura census from client data: per class/spec, the passive spells a player learns from
# its class/racial/general skill lines (SkillLineAbility AcquireMethod 1/2) and its specialization.
import sys, collections
sys.path.insert(0, '/home/accoleon/wowmidnight/dev-tools/wowdb2')
import wowdb2
sla = wowdb2.open_table("SkillLineAbility"); sl = wowdb2.open_table("SkillLine")
misc = wowdb2.open_table("SpellMisc"); eff = wowdb2.open_table("SpellEffect")
specs = wowdb2.open_table("SpecializationSpells"); chrspec = wowdb2.open_table("ChrSpecialization")
PERIODIC = {3,8,20,21,23,24,48,53,62,64,89,162,226,227}
AREA = {35,65,119,128,129,143,174,202,271}
AURA_EFF = {6} | AREA
attr0 = {}; dur = {}
for r in misc.by_id.values():
    if r['DifficultyID'] == 0: attr0[r['SpellID']] = r['Attributes1']; dur[r['SpellID']] = r['DurationIndex']
effs = collections.defaultdict(list)
for r in eff.by_id.values():
    if r['DifficultyID'] == 0: effs[r['SpellID']].append((r['Effect'], r['EffectAura'], r['EffectAuraPeriod']))
def kind(s):
    if not (attr0.get(s, 0) & 0x40): return None
    e = effs.get(s, [])
    if not any(x[0] in AURA_EFF for x in e): return 'passive-noaura'
    if any(x[0] in AREA for x in e): return 'area'
    if any(x[0] in AURA_EFF and x[1] in PERIODIC for x in e): return 'periodic'
    return 'static'
cat = {r.id: r['CategoryID'] for r in sl.by_id.values()}
srci = wowdb2.open_table("SkillRaceClassInfo")
skillClass = collections.defaultdict(int)  # class skill line -> classes that have it (0 = any)
for r in srci.by_id.values():
    skillClass[r['SkillID']] |= (r['ClassMask'] if r['ClassMask'] > 0 else -1)
def classSpells(cls):
    bit = 1 << (cls - 1); out = set()
    for r in sla.by_id.values():
        if r['AcquireMethod'] not in (1, 2): continue
        if cat.get(r['SkillLine']) not in (7,):  # class skill lines
            continue
        if r['ClassMask'] and not (r['ClassMask'] & bit): continue
        sc = skillClass.get(r['SkillLine'], 0)
        if sc != -1 and not (sc & bit): continue  # another class's skill line
        out.add(r['Spell'])
    return out
general = set()
for r in sla.by_id.values():
    if r['AcquireMethod'] in (1, 2) and cat.get(r['SkillLine']) in (6, 8, 10) and not r['ClassMask']:
        general.add(r['Spell'])
specByClass = collections.defaultdict(list)
for r in chrspec.by_id.values():
    specByClass[r['ClassID']].append(r.id)
specSpells = collections.defaultdict(set)
for r in specs.by_id.values(): specSpells[r['SpecID']].add(r['SpellID'])
tot = collections.Counter()
print("class spec | passive auras: static periodic area | passive no-aura")
for cls in range(1, 14):
    base = classSpells(cls) | general
    for sp in specByClass.get(cls, []):
        c = collections.Counter(kind(s) for s in base | specSpells[sp])
        print(f"{cls:2d} {sp:4d} | {c['static']:4d} {c['periodic']:3d} {c['area']:3d} | {c['passive-noaura']:3d}")
