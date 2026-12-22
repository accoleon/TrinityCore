"""Every spell with SPELL_ATTR8_HASTE_AFFECTS_DURATION, grouped by channel or aura, periodic effect, hasted period and class spell.
Columns: group | id | name | SpellClassSet | duration ms | S spell haste, M melee haste on the period, I extra initial period, P extends on refresh,
R rolling, A ability | periodic effects (index, effect, aura, period) | all effects. Usage: spells.py > spells.txt"""
import sys,collections
sys.path.insert(0,"/home/accoleon/wowmidnight/dev-tools/wowdb2")
import wowdb2
T=wowdb2.open_table
ids=collections.defaultdict(list)
for r in T("SpellMisc").records:
    a=[(r.get(f"Attributes{k+1}") or 0)&0xffffffff for k in range(17)]
    if a[8]&0x20000: ids[r.get("SpellID")].append((r,a))
print(len(ids), "spells")
dur=T("SpellDuration")
cl={}
for r in T("SpellClassOptions").records:
    if r.get("SpellID") in ids: cl[r.get("SpellID")]=r.get("SpellClassSet")
name=T("SpellName")
eff=collections.defaultdict(list)
for r in T("SpellEffect").records:
    if r.get("SpellID") in ids: eff[r.get("SpellID")].append(r)
c=collections.Counter()
rows=[]
for i in sorted(ids):
    m,a=ids[i][0]
    d=dur.id(m.get("DurationIndex")) if m.get("DurationIndex") else None
    ms=d.get("Duration") if d else 0
    ch=bool(a[1]&0x44)
    fl="".join(x for x,(k,b) in dict(I=(5,0x200),S=(5,0x2000),M=(8,0x400000),R=(10,0x4000),P=(13,0x100000),A=(0,0x10)).items() if a[k]&b)
    per=[(r.get("EffectIndex"),r.get("Effect"),r.get("EffectAura"),r.get("EffectAuraPeriod")) for r in eff[i] if r.get("EffectAuraPeriod")]
    k=("channel" if ch else "aura", "periodic" if per else "noperiod", "hastedperiod" if set(fl)&{"S","M"} else "-", "class" if cl.get(i) else "other")
    c[k]+=1
    n=name.id(i)
    rows.append((k,i,n.get("Name") if n else "?",cl.get(i,0),ms,fl,per,[(r.get("EffectIndex"),r.get("Effect"),r.get("EffectAura")) for r in eff[i]]))
for k,v in sorted(c.items()): print(v,k)
FAM={3:'mage',4:'warrior',5:'warlock',6:'priest',7:'druid',8:'rogue',9:'hunter',10:'paladin',11:'shaman',15:'death knight',53:'monk',57:'warlock pet',107:'demon hunter',224:'evoker'}
f=collections.Counter((r[0][0],FAM.get(r[3],r[3])) for r in rows if r[0][1]=='periodic' and r[0][2]=='hastedperiod' and r[0][3]=='class')
print('periodic, hasted period, by class:', ', '.join(f'{k[1]} {k[0]} {v}' for k,v in sorted(f.items(),key=str)))
for r in rows: print(*r,sep=" | ")
