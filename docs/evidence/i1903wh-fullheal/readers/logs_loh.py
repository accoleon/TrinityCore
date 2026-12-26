"""logs_loh.py LOG.pkl...: every great instant answer of the logged healers: on whom, the target's health before, seconds since it fell below 50 and 25 percent, fight place, the healer's other casts 3 s before and after."""
import pickle,sys,bisect,collections as C
ANS={633:'LoH',471195:'LoH',1022:'BoP',204018:'Spellw',6940:'Sac',47788:'GuardianSp',33206:'PainSup',102342:'Ironbark',98008:'SpiritLink'}
def nm(d,a):
    x=d['ab'].get(a); return x.get('name') if isinstance(x,dict) else str(x or a)
def hp(d):
    pl=d['pl']; H=C.defaultdict(list)
    for ty in('Casts','DamageTaken','Healing'):
        for e in d['T'].get((ty,'Friendlies'),[]):
            w=e.get('targetID') if e.get('resourceActor')==2 else e.get('sourceID')
            if w in pl and (e.get('maxHitPoints') or 0)>1000: H[w].append((e['timestamp'],100*(e.get('hitPoints') or 0)/e['maxHitPoints'],e.get('x'),e.get('y')))
    for v in H.values(): v.sort(key=lambda r:r[0])
    return H
if __name__=='__main__':
    for f in sys.argv[1:]:
        d=pickle.load(open(f,'rb')); pl=d['pl']; z=d['zero']; H=hp(d)
        for e in d['T']['Casts','Friendlies']:
            a=e.get('abilityGameID')
            if e['type']!='cast' or a not in ANS or e.get('sourceID') not in pl: continue
            t=e['timestamp']; g=e.get('targetID') if e.get('targetID') in pl else e['sourceID']; v=H[g]; ts=[x[0] for x in v]
            j=bisect.bisect_left(ts,t-15)-1; h=v[j][1] if j>=0 else -1
            def since(p):
                k=j; lo=None
                while k>=0 and v[k][1]<p: lo=v[k][0]; k-=1
                return None if lo is None else (t-lo)/1000
            low=min([x[1] for x in v if t-3000<=x[0]<=t] or [h]); after=min([x[1] for x in v if t+200<x[0]<=t+5000] or [-1])
            ot=[('%+.1f'%((o['timestamp']-t)/1000))+' '+nm(d,o['abilityGameID'])+('*' if o.get('targetID')==g else '') for o in d['T']['Casts','Friendlies'] if o['type']=='cast' and o.get('sourceID')==e['sourceID'] and abs(o['timestamp']-t)<=3000 and o is not e and not o.get('fake')]
            hits=[f"{nm(d,x.get('abilityGameID'))} {100*((x.get('amount') or 0)+(x.get('absorbed') or 0))/(x.get('maxHitPoints') or 1):.0f}" for x in d['T']['DamageTaken','Friendlies'] if x.get('targetID')==g and t-2500<=x['timestamp']<=t and (x.get('amount') or 0)>.08*(x.get('maxHitPoints') or 1e9)]
            f2=lambda x:'-' if x is None else '%.1f'%x
            print(d['ref'],pl[e['sourceID']]['spec'],'%.0f'%((t-z)/1000),ANS[a],'on',pl[g]['spec']+(' SELF' if g==e['sourceID'] else ''),'hp %.0f'%h,'low3s %.0f'%low,'under50 %s s under25 %s s'%(f2(since(50)),f2(since(25))),'min5s after %.0f'%after,'| hits',', '.join(hits),'| own',', '.join(ot))
