import sqlite3,sys
c=sqlite3.connect('/tmp/nw/dbc/s.sqlite')
nm=lambda i:(c.execute('select * from SpellName where rid=?',(i,)).fetchone() or ['?'])[-1]
for sid in map(int,sys.argv[1:]):
    fam=c.execute('select SpellClassSet,SpellClassMask1,SpellClassMask2,SpellClassMask3,SpellClassMask4 from SpellClassOptions where SpellID=?',(sid,)).fetchone()
    lab=[r[0] for r in c.execute('select LabelID from SpellLabel where parent=?',(sid,))]
    print('##',sid,c.execute('select * from SpellName where rid=?',(sid,)).fetchone(),fam,lab)
    for r in c.execute('select parent,EffectIndex,EffectAura,EffectBasePoints,EffectMiscValue1,EffectMiscValue2,EffectSpellClassMask1,EffectSpellClassMask2,EffectSpellClassMask3,EffectSpellClassMask4 from SpellEffect where EffectAura in(107,108,218,219)'):
        if r[2] in(218,219):
            if r[5] in lab: print('  label',r[:6],nm(r[0]))
        elif fam and any(int(a)&int(b) for a,b in zip(fam[1:],r[6:])):
            f=c.execute('select SpellClassSet from SpellClassOptions where SpellID=?',(r[0],)).fetchone()
            if f and f[0]==fam[0]: print('  mask',r[:5],nm(r[0]))
