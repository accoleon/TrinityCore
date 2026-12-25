import sys,sqlite3,subprocess; sys.path.insert(0,'/home/accoleon/wowmidnight/dev-tools/wowdb2')
import wowdb2
db=sqlite3.connect('/tmp/nn/w/nn.sqlite'); used={r[0]:r[1] for r in db.execute("select spell,count(*) from member_aura group by 1")}
eff=wowdb2.open_table('SpellEffect'); mods=set()
for a in(107,108,218,219):
    for r in eff.find(EffectAura=a): mods.add(r.parent_id if r.parent_id is not None else r.as_dict().get('SpellID'))
c=[]
for r in wowdb2.open_table('SpellAuraOptions').find():
    d=r.as_dict(); s=r.parent_id if r.parent_id is not None else d.get('SpellID')
    pm=d.get('ProcTypeMask1',d.get('ProcTypeMask')); m1,m2=(pm,d.get('ProcTypeMask2')) if not isinstance(pm,(list,tuple)) else pm
    if s in used and s in mods and m1==0 and m2: c.append((s,m2,d['ProcCharges'],d['CumulativeAura']))
c=sorted(set(c)); q=subprocess.run(['/home/accoleon/wowmidnight/tools/observe/observe','i1903nn','db','--database','world','select SpellId from spell_proc where SpellId in (%s)'%','.join(str(x[0]) for x in c)],capture_output=True,text=True).stdout.split()
nm=wowdb2.open_table('SpellName')
for s,m2,ch,cu in c: print(s,nm.by_id(s).as_dict() if hasattr(nm.by_id,'__call__') else nm.by_id.get(s),'mask2',m2,'charges',ch,'stacks',cu,'applied',used[s],'row' if str(s) in q else 'NO ROW')
