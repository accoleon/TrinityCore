# per log and for the wave: do Chain Lightning, Divine Guidance and Rune of Unleashed Fire strike Magma / Volatile Totems, against their strikes on other creatures while a totem stands
import pickle,sys,collections as C,os
os.chdir('/tmp/qe'); sys.path.insert(0,'/tmp/qe')
IDS={188443:'Chain Lightning',433808:'Divine Guidance',1286970:'Rune of Unleashed Fire',459497:'Nimble Flurry'}
R=C.defaultdict(lambda:[0,0,0])
for x in ('24460440','23351536','23320902','24953478','26582959','26019547','27677950'):
    d=pickle.load(open(f'log-{x}.pkl','rb')); act=d['act'];T=d['T']; ids={i for i,a in act.items() if a.get('gameID') in (248666,272074)}
    span=C.defaultdict(lambda:[1e18,0])
    for e in T['DamageDone','Friendlies']+[dict(targetID=e.get('sourceID'),targetInstance=e.get('sourceInstance',0),timestamp=e['timestamp']) for e in T['DamageTaken','Friendlies']]:
        if e.get('targetID') in ids: s=span[e['targetID'],e.get('targetInstance',0)]; s[0]=min(s[0],e['timestamp']); s[1]=max(s[1],e['timestamp'])
    sp=list(span.values())
    for e in T['DamageDone','Friendlies']:
        a=e.get('abilityGameID')
        if a in IDS:
            if e.get('targetID') in ids: R[IDS[a]][0]+=1
            elif any(p<=e['timestamp']<=q for p,q in sp): R[IDS[a]][1]+=1
            else: R[IDS[a]][2]+=1
print('logs {spell: [strikes on a totem, on others while one stands, on others else]}',dict(R))
