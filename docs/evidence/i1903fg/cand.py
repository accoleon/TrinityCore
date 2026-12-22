import sys,collections,pickle,sqlite3,re,glob,subprocess; sys.path.insert(0,'/home/accoleon/wowmidnight/dev-tools/wowdb2')
import wowdb2
T=wowdb2.open_table
R='/home/accoleon/wowmidnight/stacks/active/i1903fg/tree/'
FAM={3:'Mage',4:'Warrior',5:'Warlock',6:'Priest',7:'Druid',8:'Rogue',9:'Hunter',10:'Paladin',11:'Shaman',15:'DeathKnight',53:'Monk',107:'DemonHunter',224:'Evoker'}
name={k:r['Name'] for k,r in T('SpellName').by_id.items()}
opt={}
allr=lambda t:T(t).by_id.values()
for r in allr('SpellAuraOptions'):
    if not r['DifficultyID']: opt[r['SpellID']]=(r['ProcCharges'],r['CumulativeAura'],r['ProcTypeMask1'],r['ProcChance'],r['SpellProcsPerMinuteID'])
cls={}
for r in allr('SpellClassOptions'): cls[r['SpellID']]=(r['SpellClassSet'],[r['SpellClassMask%d'%i]&0xffffffff for i in (1,2,3,4)])
lab=collections.defaultdict(set)
for r in allr('SpellLabel'): lab[r['SpellID']].add(r['LabelID'])
eff=collections.defaultdict(list)
KE=['EffectIndex','Effect','EffectAura','EffectBasePoints','EffectMiscValue1','EffectMiscValue2','EffectTriggerSpell','EffectAttributes']
for r in allr('SpellEffect'):
    if r['DifficultyID']: continue
    eff[r['SpellID']].append([r[k] for k in KE]+[[r['EffectSpellClassMask%d'%i]&0xffffffff for i in(1,2,3,4)]])
# reachable
src=collections.defaultdict(set)
for r in allr('TraitDefinition'):
    for k in('SpellID','VisibleSpellID','OverridesSpellID'):
        if r[k]: src[r[k]].add('talent')
for r in allr('SpecializationSpells'): src[r['SpellID']].add('spec')
for r in allr('SkillLineAbility'):
    if r['ClassMask'] and cls.get(r['Spell'],(0,))[0] in FAM: src[r['Spell']].add('class')
for r in allr('ItemSetSpell'): src[r['SpellID']].add('set%d'%r['ItemSetID'])
frontier=list(src)
while frontier:
    n=[]
    for s in frontier:
        for e in eff.get(s,()):
            t=e[6]
            if t and t not in src: src[t].add('trigger<%d'%s); n.append(t)
    frontier=n
scr=set()
for f in glob.glob(R+'src/server/scripts/Spells/*.cpp'):
    scr|={int(x) for x in re.findall(r'=\s*(\d{4,7})\b',open(f).read())}
mods=[]
for s,L in eff.items():
    for e in L:
        if e[2] in(107,108,218,219) and e[4]==37: mods.append((s,e))
db=sqlite3.connect('/tmp/fg/ev.sqlite')
seen=collections.Counter(dict(db.execute("select abil,count(*) from e where type like '%buff%' group by 1")))
def raisers(s):
    o=[]
    fam,m=cls.get(s,(0,[0]*4))
    for t,e in mods:
        if e[2] in(218,219): ok=e[5] in lab[s]
        else: ok=cls.get(t,(0,))[0]==fam and any(a&b for a,b in zip(m,e[8]))
        if ok: o.append((t,e[3]))
    return o
def db_q(q):
    return [l.split('\t') for l in subprocess.run(['/home/accoleon/wowmidnight/tools/observe/observe','i1903fg','db','--database','world',q],capture_output=True,text=True).stdout.splitlines()]
if __name__=='__main__':
    pickle.dump((name,opt,cls,dict(eff),{k:v for k,v in src.items()},scr,seen,{s:raisers(s) for s,o in opt.items() if o[0] or s in seen or s in src}),open('/tmp/fg/data.pkl','wb'))
    print(len(mods),'max stack mods', len(src))
