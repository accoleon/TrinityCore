"""gaps.py LOG...: stretches of 5 s or more without a cast of a non-tank player in the 80 s before the boss that a trip to a pool fits into: places before and after, blows on it, and where the tank's fight is"""
import pickle,math,sys,collections
POOL={458:(4219.1,-5087.8),498:(4248.1,-5169.5)}
for rid in sys.argv[1:]:
    d=pickle.load(open(f'logs/{rid}.pkl','rb')); pl=d['players']; b0=d['boss'][0]; act=d['actors']
    tr={p:sorted((s[0],s[2],-s[1]) for s in d['pos'].get(f'{p}.0',[])) for p in pl}
    tank=[p for p in pl if pl[p]['role']=='tank'][0]
    inst={}
    for e in d['DamageDone']+d['DamageTaken']:
        for k in((e.get('targetID'),e.get('targetInstance',0)),(e.get('sourceID'),e.get('sourceInstance',0))):
            if k[0] in act and act[k[0]][2]=='NPC' and not act[k[0]][1] and act[k[0]][0]!='The Hoardmonger': inst[k]=min(inst.get(k,1e9),e['t'])
    pk=sorted((round(t-b0,1),act[k[0]][0][:22]) for k,t in inst.items() if b0-75<t<b0)
    print('==',rid,'boss',round(b0),'joins',pk)
    for p in pl:
        if p==tank: continue
        c=sorted(e['t'] for e in d['Casts'] if e.get('sourceID')==p and b0-85<e['t']<b0+6)
        for a,b in zip(c,c[1:]):
            if b-a<4.5: continue
            A=max((q for q in tr[p] if q[0]<=a+.3),default=None); Z=min((q for q in tr[p] if q[0]>=b-.3),default=None)
            mid=[q for q in tr[p] if a<q[0]<b]
            for n,o in POOL.items():
                near=min([math.dist(o,q[1:]) for q in mid+[A,Z] if q])
                need=(math.dist(A[1:],o)+math.dist(o,Z[1:])-8)/10+3
                if near<16 or need<b-a and near<45:
                    tq=min(tr[tank],key=lambda q:abs(q[0]-(a+b)/2))
                    hit=[(round(e['t']-a,1),d['ab'].get(e['abilityGameID'])) for e in d['DamageTaken'] if e['targetID']==p and a<=e['t']<=b and not e.get('tick')]
                    print('  ',n,pl[p]['spec'][-10:],'from',round(a-b0,1),'for',round(b-a,1),'nearest',round(near),'before',[round(v) for v in A[1:]],'after',[round(v) for v in Z[1:]],'tank to pool',round(math.dist(tq[1:],o)),'hit',hit[:3])
