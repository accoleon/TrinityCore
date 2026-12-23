from db2_rows import *
import re,collections
N={(v.get('ID') or i):str(v.get('Name') or v.get('Name_lang') or list(v.values())[-1]) for i,v in rows('SpellName') if i}
SE=collections.defaultdict(list)
for i,v in prow('SpellEffect'):
    v['SpellID']=v['PARENT']; SE[v['PARENT']].append(v)
E={}
if __name__=='__main__':
    print(list(rows('SpellEffect'))[0][1].keys())
    ELE=set(range(137,151))|set(range(462,473))
    print('SETTERS')
    for s,l in SE.items():
        x=[(v['EffectMiscValue1'],v['EffectBasePoints']) for v in l if v['Effect']==336 and v['EffectMiscValue1'] in ELE]
        if x: print(s,N.get(s),x if len(x)<4 else x, [ (v['Effect'],v['EffectMiscValue1'],v['EffectTriggerSpell']) for v in l if v['Effect']!=336])
    print('NAMES')
    for s,n in sorted(N.items()):
        if s>1220000 and re.search(r'prey|ambush|anguish|riposte|bloodsworn|hunt\b|hunt |nebulor|\btrap|final strike|crystal.*vessel|phase - ',n or '',re.I): print(s,n,[(v['Effect'],v['EffectAura'],v['EffectMiscValue1'],v['EffectMiscValue2'],v['EffectTriggerSpell']) for v in SE[s]][:5])
