# every spell a player class or race has whose text speaks of movement impairment, or whose effects end or prevent a root (Mechanic 7), from the client data
import sys,re,collections as C
sys.path.insert(0,'/home/accoleon/wowmidnight/dev-tools/wowdb2')
from wowdb2 import db2
O=db2.DB2.open
sl={r.id:r for r in O('SkillLine').records}
own=C.defaultdict(set)
for r in O('SkillLineAbility').records:
    s=sl.get(r['SkillLine'])
    if s and s['CategoryID'] in(7,): own[r['Spell']].add('class:'+str(s['DisplayName']))
    if s and 'Racial' in str(s['DisplayName']): own[r['Spell']].add('race:'+str(s['DisplayName']))
for r in O('SpecializationSpells').records: own[r['SpellID']].add('spec%s'%r['SpecID'])
for r in O('TraitDefinition').records:
    for f in('SpellID','VisibleSpellID'):
        if r[f]: own[r[f]].add('talent')
fam={r['SpellID']:r['SpellClassSet'] for r in O('SpellClassOptions').records}
FN={3:'Mage',4:'Warrior',5:'Warlock',6:'Priest',7:'Druid',8:'Rogue',9:'Hunter',10:'Paladin',11:'Shaman',15:'DeathKnight',53:'Monk',107:'DemonHunter',224:'Evoker',0:'-'}
nm={r.id:r['Name'] for r in O('SpellName').records}
eff=C.defaultdict(list)
trig={}
for r in O('SpellEffect').records:
    s=r['SpellID']; a=r['EffectAura']; e=r['Effect']; m=r['EffectMiscValue1']
    if e in(64,3,142,151) and r['EffectTriggerSpell'] or a in(23,42): eff[s].append(('trig',r['EffectTriggerSpell']))
    if a==77 and m in(7,11): eff[s].append('immune:%s'%{7:'ROOT',11:'snare'}[m])
    if a==147: eff[s].append('immuneset:%d'%m)
    if a==39: eff[s].append('school:%d'%m)
    if e==108 and m in(7,11): eff[s].append('dispel_mech:%s'%{7:'ROOT',11:'snare'}[m])
    if a==36: eff[s].append('form:%d'%m)
out=[]
for r in O('Spell').records:
    if r.id not in own: continue
    d=str(r['Field3'] or ''); E=[x for x in eff[r.id] if not isinstance(x,tuple)]
    for x in eff[r.id]:
        if isinstance(x,tuple): E+=['->%d %s'%(x[1],y) for y in eff.get(x[1],[]) if not isinstance(y,tuple)]
    t=re.search(r'[^.\n]*(movement.impair|movement impairing|snare|\broots?\b|rooted|immobiliz|immun|loss of control|all magical effects|harmful spells|unstoppable|freeing)[^.\n]*',d,re.I)
    if t or any(not x.startswith('school:0') for x in E): out.append((FN.get(fam.get(r.id,0),fam.get(r.id)),r.id,nm.get(r.id),sorted(own[r.id])[:2],E[:6],(t.group(0).strip()[:210] if t else '')))
for o in sorted(out,key=lambda o:(str(o[0]),str(o[2]))): print('|'.join(map(str,o)))
