import sys
sys.path.insert(0,'/home/accoleon/wowmidnight/dev-tools/wowdb2')
import wowdb2
n=wowdb2.open_table("SpellName"); L=wowdb2.open_table("SpellLabel")
co=wowdb2.open_table("SpellClassOptions")
want={int(x) for x in "3340 3341 2740 3345 2403 3245 5977 3962 5809 2355 3531 5843 2577 5954 5955 5957 5669 6596 2930 586 640 5583 5668 3553 4195 4196 4194 6418 3602 6422 770".split()}
name=lambda s:(n.id(s).get("Name") if n.id(s) else '?')
out={}
for r in L.records:
    l=r.get("LabelID")
    if l in want: out.setdefault(l,[]).append(r.get("SpellID"))
for l in sorted(out): print(l,[(s,name(s)) for s in sorted(out[l])][:14],len(out[l]))
# families
masks={7:[('BS e2',(0x800,0,0,0)),('FD e8',(0,2,0,0)),('FD e9',(0x10,0x4000000,0,0)),('FD e15',(0,0,0,0x80000000)),('Ursoc e1',(0,0,0,0x4000000)),('Over',(0,0,0x10000000,0)),('PvpFD',(0,0,0,4)),('Mast',(0x401000,0x80,0x60200000,0x41001000)),('EmpSh e4',(0x8000,0x100000,0x400,8)),('Lac',(0x1000,0,0x40200000,0x40000000)),('BS e0',(0,0,0,0x1000)),('BS e1',(0,0,0x20000000,0))],
53:[('BM e5',(0x1000000,0,0,0)),('BM e7',(0,0x4000000,0x2000000,0)),('BM e10',(0,0x80,0,0)),('BM e11',(0x20,0,0,0)),('Exp',(0,0x100000,0,0)),('Peace',(0,0,0,8))]}
for r in co.records:
    f=r.get("SpellClassSet")
    if f in masks:
        m=[r.get("SpellClassMask%d"%i)&0xffffffff for i in (1,2,3,4)]
        for k,v in masks[f]:
            if any(a&b for a,b in zip(m,v)): out.setdefault((f,k),[]).append(r.get("SpellID"))
for k in out:
    if isinstance(k,tuple): print(k,len(out[k]),[(s,name(s)) for s in sorted(out[k])][:25])
