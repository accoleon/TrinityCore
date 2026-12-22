import sqlite3,re,sys
d=sqlite3.connect('db2.sqlite'); r=sqlite3.connect('ref.sqlite')
sp=int(sys.argv[1])
own={int(m.group(1)) for l in open('/home/accoleon/wowmidnight/stacks/active/i1903mi/tree/docs/evidence/i1903lv/loadout.txt') if (m:=re.match(r'(\d+)\s',l))}
own|={a for a, in r.execute("select distinct ab from ev where side in('target:Buffs','source:Buffs')")}
own|={370701,370695,213708,429530,429523,137010,137009,300346,270100,5487,1178,192090,93622,195707}
c=d.execute("select SpellClassSet,SpellClassMask1,SpellClassMask2,SpellClassMask3,SpellClassMask4 from SpellClassOptions where SpellID=?",(sp,)).fetchone()
print('class',c, 'labels',lab:={x for x, in d.execute("select LabelID from SpellLabel where _p=?",(sp,))})
nm=lambda i:(d.execute("select Name from SpellName where ID=?",(i,)).fetchone() or ['?'])[0]
for s,i,au,op,mv2,bp,*mk in d.execute("select _p,EffectIndex,EffectAura,EffectMiscValue1,EffectMiscValue2,EffectBasePoints,EffectSpellClassMask1,EffectSpellClassMask2,EffectSpellClassMask3,EffectSpellClassMask4 from SpellEffect where EffectAura in(107,108,218,219,271,4,537,429) and Effect in(6,202,35,65,119,143) order by _p"):
    if s not in own and '-a' not in sys.argv: continue
    hit=False
    if au in(107,108,271):
        k=d.execute("select SpellClassSet from SpellClassOptions where SpellID=?",(s,)).fetchone()
        if '-a' in sys.argv and (not k or k[0]!=c[0]): continue
        hit=any((a&0xffffffff)&(b&0xffffffff) for a,b in zip(mk,c[1:]))
    elif au in(218,219,537,429): hit=mv2 in lab or (au in(537,429) and op in lab)
    if hit: print(s,nm(s),'e%d'%i,'aura',au,'op',op,'label',mv2,'bp',bp)
