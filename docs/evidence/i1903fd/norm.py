"""One shape for our tanks and the logged ones. Times in seconds from the key start.
hit: dict(t,sp,src,key,out,net,raw,stag,hp,mx,fb,un) net = after armor, Versatility and auras, before absorbs, without Fortifying Brew.
heal: (t,who,spell,raw,eff); cast: (t,spell)."""
import json,pickle,collections,math,statistics as st
S='/tmp/i1903fd/'
REFS=[('Rq8vjW6TXLaMwYPA','+24 reference'),('vR8tTGzc4XkYZJBN','+24 second'),('GTX9FJpVA7yBbQYc','+24 third')]
STAG=124255; MAGIC_UNARM={1234681,1235125,1238725}   # refined below from the logged shares
OUT={7:'dodge',8:'parry',0:'miss',10:'immune'}
def ref(code):
    o=json.load(open(f'{S}ref-{code}.json')); T=o['tank'][0]; t0=o['meta']['startTime']; T1=(o['meta']['endTime']-t0)/1000
    N={int(k):v[0] for k,v in o['ab'].items()}; sch={int(k):int(v[1] or 1) for k,v in o['ab'].items()}; A={int(k):v['name'] for k,v in o['ac'].items()}; G={int(k):v.get('gameID') for k,v in o['ac'].items()}
    ab=collections.defaultdict(lambda:collections.Counter()); absb=collections.Counter()
    for e in o['hl']:
        if e['type']=='absorbed' and e.get('targetID')==T:
            ab[(e['timestamp'],e.get('attackerID'),e.get('attackerInstance'),e.get('extraAbilityGameID'))][e['abilityGameID']]+=e['amount']; absb[e['abilityGameID']]+=e['amount']
    hits=[];ticks=[]
    for e in o['dt']:
        if e.get('targetID')!=T: continue
        t=(e['timestamp']-t0)/1000; sp=e['abilityGameID']
        if sp==STAG: ticks.append((t,e['amount'],e.get('hitPoints'),e.get('maxHitPoints'))); continue
        b=set((e.get('buffs') or '').split('.')); net=e.get('amount',0)+e.get('absorbed',0)+max(0,e.get('overkill',0) or 0); fb='120954' in b
        a=ab.get((e['timestamp'],e.get('sourceID'),e.get('sourceInstance'),sp),{})
        if not a and e.get('absorbed',0)>0:
            for dt in range(-60,61):
                a=ab.get((e['timestamp']+dt,e.get('sourceID'),e.get('sourceInstance'),sp),{})
                if a: break
        hits.append(dict(t=t,sp=0 if sp==1 else sp,src=A.get(e.get('sourceID'),'?'),key=(e.get('sourceID'),e.get('sourceInstance')),out=OUT.get(e.get('hitType'),'hit') if net<=0 else 'hit',net=net/(.8 if fb else 1),rawnet=net,un=e.get('unmitigatedAmount',0),stag=a.get(115069,0),hp=e.get('hitPoints'),mx=e.get('maxHitPoints'),fb=fb,shuf='215479' in b,ci=a.get(1241059,0),oabs=sum(v for k,v in a.items() if k not in(115069,1241059,455179)),tick=e.get('tick',False),sch=sch.get(sp,1),arm=e.get('armor'),vers=e.get('versatility'),ap=e.get('attackPower') if e.get('resourceActor')==2 else None,zero='absorbed' in e or 'amount' in e))
    heals=[((e['timestamp']-t0)/1000,'own' if e['sourceID']==T else 'healer' ,e['abilityGameID'],e.get('amount',0)+e.get('overheal',0),e.get('amount',0),e['sourceID']) for e in o['hl'] if e['type']=='heal' and e.get('targetID')==T]
    casts=[((e['timestamp']-t0)/1000,e['abilityGameID']) for e in o['cs'] if e['type']=='cast' and e.get('sourceID')==T]
    buffs=[((e['timestamp']-t0)/1000,e['type'],e['abilityGameID']) for e in o['bf'] if e.get('targetID')==T]
    return dict(id=code,ref=True,dur=T1,hits=hits,ticks=ticks,heals=heals,casts=casts,buffs=buffs,N=N,absb=absb,deaths=[],o=None)
def ours(P):
    t0=P['t0']; hits=[];ticks=[]; f=lambda t:(t-t0)/1000
    pass
    fbc=[f(t) for t,r,k,*x in P['other'] if r=='tank' and k=='cd' and x[0]==115203]
    for h in P['hit']:
        t,sp,ent,key,src,out,dmg,mult,absd,stag,absorbs,rem,hp,mx,kill,ta,sch,vers,arm,x,y,dod,front,ok,blk=h
        if sp==STAG: ticks.append((f(t),rem,hp,mx)); continue
        up=any(0<=f(t)-c<15.2 for c in fbc); ci=sum(int(a.split(':')[1]) for a in absorbs.split(',') if a.startswith('1241059:')) if absorbs else 0
        net=dmg/mult+absd
        hits.append(dict(t=f(t),sp=sp,src=src,key=key,out=out if net<=0 else 'hit',net=net,rawnet=net,un=0,stag=stag,hp=hp,mx=mx,fb=up,shuf='215479' in (ta or '215479'),ci=ci,oabs=max(0,absd-stag-ci-sum(int(a.split(':')[1]) for a in absorbs.split(',') if a.startswith('455179:'))) if absorbs else 0,tick=False,sch=sch,arm=arm,vers=vers,ta=ta,x=x,y=y,mult=mult,over=ok,rem=rem))
    heals=[(f(t),'own' if r=='tank' else r,sp,a,e,r) for t,r,sp,a,e,hp,mx,cr in P['heal']]
    return dict(id=P['set']+'/'+str(P['run'])+P['suf'],ref=False,hits=hits,ticks=ticks,heals=heals,casts=[(f(t),s) for t,s,ok,*_ in P['cast']],fbc=fbc,P=P,deaths=[(f(t),q) for t,r,k,q,*_ in P['death'] if r=='tank' and k=='died'],clears=[(f(t),*r) for t,*r in P['clear']],dur=max([h['t'] for h in hits] or [0]))
def load(sets): return [ours(P) for s in sets for P in pickle.load(open(f'{S}t_{s}.pkl','rb')) if P['level']==24]
