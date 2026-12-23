import pickle,os,collections as C,statistics as st
L=pickle.load(open('log.pkl','rb')); ab=L['ab']; sp=L['sp']
D=[e for e in L['DamageDone'] if e['abilityGameID']==447258 and e['type']=='damage']; print('log FR source',C.Counter((e['sourceID'],L['A'].get(e['sourceID'],{}).get('gameID')) for e in D),'hits',len(D))
def grp(ts,w=.06):
    g=[]
    for t in sorted(ts):
        if g and t-g[-1][0]<w: g[-1].append(t)
        else: g.append([t])
    return g
g=grp([e['t'] for e in D]); print('casts',len(g),C.Counter(map(len,g)))
ca=[e for e in L['Casts'] if e['sourceID']==8 and e['type']=='cast']; k=C.Counter(e['abilityGameID'] for e in ca); print('log casts',[(ab.get(s),s,n) for s,n in k.most_common(25)])
aw=[(e['t'],e['type']) for e in L['Buffs'] if e['abilityGameID']==434255 and e['targetID']==8]; print('active',len(aw),aw[:12])
act=[];a=None
for t,y in aw:
    if y=='applybuff': a=t
    elif y=='removebuff' and a is not None: act.append((a,t)); a=None
sh=[e['t'] for e in ca if e['abilityGameID'] in(415091,53600)]; i=[t for t in sh if any(a<=t<=b for a,b in act)]
print('active s',sum(b-a for a,b in act),'SotR',len(sh),'inside',len(i),'inside with FR',sum(any(-.05<x[0]-t<1.5 for x in g) for t in i),'outside with FR',sum(any(0<=x[0]-t<.3 for x in g) for t in sh if t not in i))
print('delay',sorted(round(min((x[0]-t for x in g if x[0]>=t-.05),default=99),2) for t in i)[:40])
print('FR amounts per count',{n:round(st.median(e['amount'] for x in g if len(x)==n for e in D if x[0]<=e['t']<=x[-1] and e['hitType']==1)/1e3,1) for n in set(map(len,g)) if any(e['hitType']==1 for x in g if len(x)==n for e in D if x[0]<=e['t']<=x[-1])})
for d in ('mj','nb'):
  for f in sorted(os.listdir(d+'/p')):
    if f[0]=='c': continue
    P=pickle.load(open(f'{d}/p/{f}','rb')); h=next(k for k,v in P['mem'].items() if v=='Holy'); T=P['ev'][-1][0]
    fr=[e[0] for e in P['ev'] if e[1]==h and e[2:4]==('damage','done') and e[4]['spell']==447258]; q=grp(fr)
    cv=C.Counter(e[4]['spell'] for e in P['ev'] if e[1]==h and e[2]=='rotation' and e[3] in('cast_verified','cast_unverified'))
    print(d,f[:2],'s',round(T),'FR hits/min',round(len(fr)*60/T,1),'casts/min',round(len(q)*60/T,2),dict(sorted(C.Counter(map(len,q)).items())),'SotR',cv[415091]+cv[53600],'AW',cv[31884],'per min',{s:round(n*60/T,1) for s,n in cv.most_common(14)})
