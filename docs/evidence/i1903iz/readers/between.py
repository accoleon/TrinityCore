"""between.py NAME=DB:RUN ...: members but the Tank hit two or three times by throws 1234734 in one Supplies, references then ours: health at the first hit, share of the unmitigated hit that lands, healing received between the first and
the last hit by source (healer, itself, others) and the casts of it, health after the last, deaths."""
import sys,bisect;sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__)));from ours_throws import *;import json
OWNN={108271:'Astral',118038:'DbtS',1966:'Feint',5277:'Evasion',31224:'Cloak',22812:'Barkskin',61336:'SurvInst',22842:'FrenzReg',5487:'Bear',1307578:'Vessel',386208:'DefStance',31224:'Cloak',185311:'Vial',184364:'DB?',202168:'ImpV',97462:'Rally',98008:'SLT',498:'DivProt',642:'Bubble',184662:'ShVeng',48792:'IBF',48707:'AMS',198589:'Blur',212800:'Blur',196718:'Dark',6789:'x',45182:'CheatD',31230:'CheatD',387174:'?',1022:'BoP',6262:'HS',431416:'pot',1234768:'pot',271884:'pot'}
def refs():
    import ref_hits as X
    from ref_throws_cfg import REF
    for sel,(a,b) in REF.items():
        r=X.mpc.resolve_ref(sel,X.mpc.WclCache(X.mpc.runtime_root()/'cache'/'warcraftlogs'));pl=r.players();fs=r.fs;P=r.positions()
        nm={k:v['spec'].split('-')[1][:6] for k,v in pl.items()};tank=next(k for k,v in pl.items() if v['role']=='tank');healer=next(k for k,v in pl.items() if v['role']=='healer')
        mx={m:med([q[5] for q in P.get(f'{m}.0',[]) if q[5] and a<q[0]<b]) for m in pl};own=r.owner()
        dt=[e for e in r.events('DamageTaken','Friendlies',a,b,check=False) if e['type']=='damage'];he=[(fs(e['timestamp']),e) for e in r.events('Healing','Friendlies',a,b,check=False) if e['type']=='heal']
        ca=[(fs(e['timestamp']),e) for e in r.events('Casts','Friendlies',a,b,check=False) if e['type']=='cast'];bu=[(fs(e['timestamp']),e) for e in r.events('Buffs','Friendlies',a,b,check=False)]
        dth=[(fs(e['timestamp']),e['targetID']) for e in r.events('Deaths','Friendlies',a,b,check=False)] 
        th=[(fs(e['timestamp']),e) for e in dt if e['abilityGameID']==1234734];S=[]
        for t,e in th:
            if not S or t-S[-1][0][0]>10:S.append([])
            S[-1].append((t,e))
        for s in S:
            for m in pl:
                v=[(t,e) for t,e in s if e['targetID']==m]
                if m==tank or not v: continue
                hits=[(t,e.get('amount',0)/mx[m],e.get('absorbed',0)/mx[m],e.get('hitPoints',0)/mx[m]) for t,e in v];t0,t1=v[0][0],v[-1][0]
                H=C.Counter()
                for t,e in he:
                    if e['targetID']==m and t0<=t<t1: src=e['sourceID'];src=own.get(src,src);H['healer' if src==healer and m!=healer else 'own' if src==m else 'other']+=e.get('amount',0)/mx[m]
                act=[(round(t-t0,1),OWNN.get(e['abilityGameID'],e['abilityGameID'])) for t,e in ca if e['sourceID']==m and e['abilityGameID'] in OWNN and t0-9<t<t1+1]
                hc=[(round(t-t0,1),e['abilityGameID'],nm.get(e.get('targetID'),'-')) for t,e in ca if e['sourceID']==healer and t0-2.5<t<t1+.2 and e['abilityGameID'] in(8004,77472,1064,61295,73685,98008,108280,5394,114052,974,20473,82326,85673,33763,8936,18562,157153,1267068)]
                yield dict(n=r.label[:6],who=nm[m],sec=t0-a,hits=hits,H=H,act=act,hc=hc,died=any(x==m and t0<=y<=t1+3 for y,x in dth),dz=len(dth))
def ours(name,spec):
    for p in pulls(spec):
        S=[]
        for x in p['T']:
            if x[2]['outcome'] in('reflect','immune','miss'): continue
            if not S or x[0]-S[-1][0][0]>10:S.append([])
            S[-1].append(x)
        q=','.join(map(str,p['who']))
        for s in S:
            a,b=s[0][0]-9,s[-1][0]+1
            ev=[((t-p['o'])/1000,g,f,y,json.loads(pl)) for t,g,f,y,pl in p['c'].execute(f"select t,guid,feature,type,payload from event where run_id=? and t between ? and ? and guid in({q}) and ((feature='heal' and type='done') or type='cast_verified')",(p['run'],p['o']+int(a*1000),p['o']+int(b*1000)))]
            for g,w in p['role'].items():
                v=[x for x in s if x[1]==w]
                if w=='Tank' or not v: continue
                hits=[(t,d['health_removed']/d['max_hp'],d['absorbed']/d['max_hp'],d['hp']/d['max_hp']) for t,_,d in v];t0,t1=v[0][0],v[-1][0];H=C.Counter()
                for t,gg,f,y,d in ev:
                    if f=='heal' and y=='done' and d['target']==p['who'][g] and t0<=t<t1: H['own' if gg==g else 'healer' if p['role'][gg]=='Healer' else 'other']+=d['effective']/d['target_max_hp']
                act=[(round(t-t0,1),OWNN[d['spell']]) for t,gg,f,y,d in ev if y=='cast_verified' and gg==g and d['spell'] in OWNN and t0-9<t<t1+1]
                hc=[(round(t-t0,1),d['spell'],next((p['role'][k][:6] for k,n in p['who'].items() if n==d.get('target')),'-')) for t,gg,f,y,d in ev if y=='cast_verified' and p['role'][gg]=='Healer' and t0-2.5<t<t1+.2 and d['spell'] in(8004,77472,1064,61295,73685,98008,108280,5394,114052)]
                yield dict(n=name+p['party'],who=w,sec=t0,hits=hits,H=H,act=act,hc=hc,died=any(x==w and t0<=y<=t1+3 for y,x in p['died']),nth=p['nth'],lust=0)
def summ(name,V):
    V2=[v for v in V if len(v['hits'])>1]
    for lab,F in (('all',lambda v:1),('healer',lambda v:v['who'] in('Healer','Restor')),('Feral',lambda v:v['who']=='Feral'),('other dealers',lambda v:v['who'] not in('Feral','Healer','Restor'))):
        W=[v for v in V2 if F(v)]
        if not W: continue
        pre=[v['hits'][0][3]+v['hits'][0][1] for v in W];aft=[v['hits'][-1][3] for v in W]
        first=[sum(v['hits'][0][1:3]) for v in W]
        print(f"  {name:7} {lab:13} members hit 2+: {len(W):3} died {sum(v['died'] for v in W):2} | health before the first {med(pre):.2f}, under .9 {sum(x<.9 for x in pre)} | damage of all but absorbed {med([sum(h[1] for h in v['hits']) for v in W]):.2f}, absorbed {med([sum(h[2] for h in v['hits']) for v in W]):.2f} | healed between: healer {st.mean([v['H']['healer'] for v in W]):.2f} itself {st.mean([v['H']['own'] for v in W]):.2f} other {st.mean([v['H']['other'] for v in W]):.2f}, per s {sum(sum(v['H'].values()) for v in W)/sum(v['hits'][-1][0]-v['hits'][0][0] for v in W):.3f} | after the last: median {med(aft):.2f}, under .1: {sum(x<.1 for x in aft)}, under .2: {sum(x<.2 for x in aft)} | an own button in the 9 s: {sum(bool(v['act']) for v in W)}")
if __name__=='__main__':
    R=list(refs());summ('refs',R);A=[]
    for a in sys.argv[1:]:
        name,spec=a.split('=');O=list(ours(name,spec));summ(name,O);A+=O
    summ('ours',A)
    for v in R+A:
        if len(v['hits'])>1: print(f"{v['n']:8} {v['who']:7} {v['sec']:6.1f} "+' '.join(f"+{h[0]-v['hits'][0][0]:.1f}:{h[1]:.2f}/{h[2]:.2f}->{h[3]:.2f}" for h in v['hits'])+f" {'DIED' if v['died'] else ''} H {dict((k,round(x,2)) for k,x in v['H'].items())} own {v['act']} healer {v['hc']}")
