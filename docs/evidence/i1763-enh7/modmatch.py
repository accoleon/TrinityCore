"""For each talent spell of the bot (talents.txt) and listed extras: the damage/periodic spell modifier effects (auras 107/108/218/219)
whose class mask (family 11) or label matches each target spell, from client data."""
import json,subprocess,sys
W='/home/accoleon/wowmidnight/dev-tools/wowdb2/bin/wowdb2'
def j(*a):
    return json.loads(subprocess.run([W,'--json',*a],capture_output=True,text=True).stdout or '[]')
targets=[int(x) for x in sys.argv[1].split(',')]
extra=[int(x) for x in sys.argv[2].split(',')] if len(sys.argv)>2 else []
tinfo={}
for t in targets:
    co=j('find','SpellClassOptions','--where',f'SpellID={t}')
    m=[co[0].get(f'SpellClassMask{i}',0)&0xffffffff for i in range(1,5)] if co else [0]*4
    labels={r['LabelID'] for r in j('find','SpellLabel','--where',f'SpellID={t}')}
    tinfo[t]=(m,labels)
spells=[int(l.split()[0]) for l in open('/tmp/i1763e7/talents.txt') if l.split()]+extra
for s in spells:
    for e in j('find','SpellEffect','--where',f'SpellID={s}'):
        if e['EffectAura'] not in (107,108,218,219): continue
        em=[e[f'EffectSpellClassMask{i}']&0xffffffff for i in range(1,5)]
        hit=[]
        for t,(m,labels) in tinfo.items():
            if e['EffectAura'] in (107,108) and any(a&b for a,b in zip(em,m)): hit.append(t)
            if e['EffectAura'] in (218,219) and e['EffectMiscValue2'] in labels: hit.append(t)
        if hit: print(s, 'eff',e['EffectIndex'],'aura',e['EffectAura'],'op',e['EffectMiscValue1'],'bp',e['EffectBasePoints'],'->',hit)
