from spell_effects import *
import pickle,sys
def tab(t,key='PARENT'):
    r=collections.defaultdict(list)
    for i,v in prow(t): r[v.get('SpellID') or v['PARENT']].append(v)
    return r
D={i:v for i,v in rows('Spell')}
M=tab('SpellMisc'); CD=tab('SpellCooldowns')
CT={i:v for i,v in rows('SpellCastTimes')}; DU={i:v for i,v in rows('SpellDuration')}; RG={i:v for i,v in rows('SpellRange')};RD={i:v for i,v in rows('SpellRadius')}
def info(s):
    m=M.get(s,[{}])[0]
    o=f"{s} {N.get(s)} | "+' || '.join(str(x).replace(chr(10),' ').replace(chr(13),'') for k,x in D.get(s,{}).items() if isinstance(x,str))
    ct=CT.get(m.get('CastingTimeIndex'),{}); du=DU.get(m.get('DurationIndex'),{}); rg=RG.get(m.get('RangeIndex'),{})
    o+=f"\n    cast={ct.get('Base')} dur={du.get('Duration')} range={[x for k,x in rg.items() if 'Max' in k][:1]} speed={m.get('Speed')} school={m.get('SchoolMask')} vis={m.get('SpellIconFileDataID')} cd={[(c.get('CategoryRecoveryTime'),c.get('RecoveryTime')) for c in CD.get(s,[])]}"
    for v in SE[s]:
        o+="\n    "+str({k.replace('Effect','E').replace('Implicit',''):x for k,x in v.items() if x and k not in('ID','SpellID','PARENT','EffectChainAmplitude','PvpMultiplier','GroupSizeBasePointsCoefficient')})
    return o
if __name__=='__main__':
    pickle.dump({s:info(s) for s in N if s and s>1215000 or s in (81040,182641)},open('/tmp/prey-sp.pkl','wb'))
