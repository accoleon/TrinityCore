"""ds.py: Death Strike's heal over the damage taken in the last 5 s and over maximum health, by Hemostasis and Vampiric Blood; log | ours."""
import pickle,os,collections as C,statistics as st,bisect
L=pickle.load(open('log.pkl','rb')); q=lambda v:[round(sorted(v)[int(len(v)*x)],3) for x in(.1,.3,.5,.7,.9)] if v else None
def spans(evs,s,who):
    r=[];a=None
    for e in evs:
        if e['abilityGameID']==s and e['targetID']==who:
            if e['type']=='applybuff': a=e['t']
            elif e['type']=='removebuff' and a is not None: r.append((a,e['t']));a=None
    return r
vb=spans(L['Buffs'],55233,1); inn=lambda r,t:any(a<=t<=b for a,b in r)
hs=[(e['t'],e.get('stack',1) if e['type']!='removebuff' else 0) for e in L['Buffs'] if e['abilityGameID']==273947 and e['targetID']==1 and e['type']!='refreshbuff']; ht=[x[0] for x in hs]
def hemo(t): j=bisect.bisect_left(ht,t-.05)-1; return hs[j][1] if j>=0 else 0
tk=[(e['t'],e.get('amount',0),e.get('absorbed',0)) for e in L['DamageTaken'] if e.get('targetID')==1 and e['type']=='damage']; tt=[x[0] for x in tk]
def last5(tk,tt,t): a=bisect.bisect_left(tt,t-5);b=bisect.bisect_right(tt,t); return sum(x[1] for x in tk[a:b]),sum(x[2] for x in tk[a:b])
R=[]; mh=[]
for e in L['Healing']:
    if e['abilityGameID']==45470 and e['type']=='heal' and e['targetID']==1:
        g=e['amount']+e.get('overheal',0)+e.get('absorbed',0); a,b=last5(tk,tt,e['t']); R.append((g/(1+.0),a,b,e['maxHitPoints'],hemo(e['t']),inn(vb,e['t']),e['hitType'],e['hitPoints']/e['maxHitPoints'],e['t']))
O=[]
for d in('mj','nb'):
  for f in sorted(os.listdir(d+'/p')):
    if f[0]=='c' : continue
    P=pickle.load(open(f'{d}/p/{f}','rb')); g=next((k for k,v in P['mem'].items() if v=='Blood'),None)
    if g is None: continue
    k=[(e[0],e[4]['health_removed'],e[4]['absorbed']) for e in P['ev'] if e[1]==g and e[2:4]==('damage','taken')]; kt=[x[0] for x in k]
    v=[e[0] for e in P['ev'] if e[1]==g and e[2]=='rotation' and e[3].startswith('cast_v') and e[4]['spell']==55233]
    for e in P['ev']:
        if e[1]==g and e[2:4]==('heal','done') and e[4]['spell']==45470:
            a,b=last5(k,kt,e[0]); p=e[4]; O.append((p['amount'],a,b,p['target_max_hp'],None,p['target_max_hp']>2.0e6,2 if p['crit'] else 1,p['target_hp_pct']/100,e[0],f[0]))
for n,X in (('log',R),('ours +24',[o for o in O if o[9]=='b']),('ours +20',[o for o in O if o[9]=='a'])):
    print(n,len(X),'crit',C.Counter(x[6] for x in X),'VB',round(st.mean(x[5] for x in X),2),'max hp',q([x[3] for x in X]),'health after/at',q([x[7] for x in X]))
    print('  gross/maxhp',q([x[0]/x[3] for x in X]),' taken 5s/maxhp',q([(x[1]+x[2])/x[3] for x in X]),'lost only',q([x[1]/x[3] for x in X]))
    for v in(0,1):
        y=[x for x in X if x[5]==v]; big=[x for x in y if (x[1]+x[2])>.6*x[3]]; sm=[x for x in y if (x[1]+x[2])<.15*x[3]]
        print('  VB',v,'big: gross/taken5',q([x[0]/(x[1]+x[2]) for x in big]),len(big),'gross/lost5',q([x[0]/max(1,x[1]) for x in big]),'| small: gross/maxhp',q([x[0]/x[3] for x in sm]),len(sm))
for h in range(6):
    y=[x for x in R if x[4]==h and not x[5]]; print('log hemostasis',h,len(y),'big',q([x[0]/(x[1]+x[2]) for x in y if x[1]+x[2]>.6*x[3]]),'small',q([x[0]/x[3] for x in y if x[1]+x[2]<.15*x[3]]))
M=[(e['t'],e['maxHitPoints']) for e in L['DamageTaken'] if e.get('targetID')==1 and e.get('maxHitPoints')]
print('log max hp no VB',q([m for t,m in M if not inn(vb,t)]),'VB',q([m for t,m in M if inn(vb,t)]),'share of events in VB',round(st.mean(inn(vb,t) for t,m in M),2)); print('VB s',round(sum(b-a for a,b in vb)),len(vb),[round(b-a,1) for a,b in vb][:20])
