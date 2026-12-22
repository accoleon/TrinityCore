import sys
sys.path.insert(0,'/home/accoleon/wowmidnight/dev-tools/wowdb2')
import wowdb2
n=wowdb2.open_table("SpellName"); sp=wowdb2.open_table("Spell"); e=wowdb2.open_table("SpellEffect"); co=wowdb2.open_table("SpellClassOptions"); L=wowdb2.open_table("SpellLabel"); ao=wowdb2.open_table("SpellAuraOptions"); cd=wowdb2.open_table("SpellCooldowns")
want=[int(x) for x in sys.argv[1:]]
W=set(want); E={};C={};LL={};A={};D={}
for r in e.records:
    s=r.get("SpellID")
    if s in W: E.setdefault(s,[]).append(r)
for r in co.records:
    s=r.get("SpellID")
    if s in W: C[s]=r
for r in L.records:
    s=r.get("SpellID")
    if s in W: LL.setdefault(s,[]).append(r.get("LabelID"))
for r in ao.records:
    s=r.get("SpellID")
    if s in W: A[s]=r
for r in cd.records:
    s=r.get("SpellID")
    if s in W: D[s]=(r.get("RecoveryTime"),r.get("CategoryRecoveryTime"),r.get("StartRecoveryTime"))
for s in want:
    r=n.id(s); print("==",s,r.get("Name") if r else '?')
    r=sp.id(s)
    if r: print("  D:",(r.get("Field3") or '')[:500]); print("  A:",(r.get("Field4") or '')[:200])
    c=C.get(s)
    if c: print("  fam",c.get("SpellClassSet"),"mask",[hex(c.get("SpellClassMask%d"%i)&0xffffffff) for i in (1,2,3,4)],"cd",D.get(s),"labels",sorted(LL.get(s,[])))
    a=A.get(s)
    if a: print("  AO",{f:a.get(f) for f in a.db2.field_names if a.get(f) and f not in("ID","SpellID")})
    for r in sorted(E.get(s,[]),key=lambda r:r.get("EffectIndex")):
        print("  e%d"%r.get("EffectIndex"),{f:r.get(f) for f in r.db2.field_names if r.get(f) and f not in("ID","SpellID","EffectIndex","GroupSizeBasePointsCoefficient")})
