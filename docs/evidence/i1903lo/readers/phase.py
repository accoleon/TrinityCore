"""presses a minute on her above and below 35 percent, the log against our seven fights; what makes the walk at 7 to 10 s"""
exec(open('ref20.py').read().split("A=float")[0])
import pickle
A,B=1301.3,1397.6
hp=[(r.fs(e['timestamp'])-A,100*e['hitPoints']/e['maxHitPoints']) for e in r.events('DamageDone','Friendlies',A,B) if e['type']=='damage' and e['targetID']==60 and e.get('maxHitPoints')]
x35=next(t for t,h in hp if h<35); print('ref below 35 at',round(x35,1),'end',B-A)
W=(12294,281000,7384,845,1269383,1464,167105,446035,260708,100,107574)
cs=[(r.fs(e['timestamp'])-A,e['abilityGameID']) for e in r.events('Casts','Friendlies',A,B) if e.get('sourceID')==4 and e['type']=='cast' and e['abilityGameID'] in W]
bs=[t for t,i in cs if i==446035]; sw=lambda t:any(0.2<t-b<4.65 for b in bs)
pr=lambda lo,hi:C.Counter(i for t,i in cs if lo<=t<hi and not(i==12294 and sw(t)))
fmt=lambda c,s:{k:round(c[k]/s*60,1) for k in W}
print('ref above',fmt(pr(0,x35),x35)); print('ref below',fmt(pr(x35,99),B-A-x35))
F=[(f,p) for f,ps in(('kd3',('rb','rc','ra')),('kd4',('sa','sc')),('kd5',('ta','td'))) for p in ps]
U=C.Counter();V=C.Counter();LU=LV=0
for f,p in F:
    v=pickle.load(open(f+'.c.pkl','rb'))[p]; l=v['b']-v['a']; c=[]; low=None
    for t,m,ft,ty,d,x,y in sorted(v['rows'],key=lambda z:z[0]):
        if ty=='cast_verified' and m=='Tret' and 0<=t<=l: c.append((t-(d.get('read_ms') or 0)/1000,d['spell']))
        if ty=='cast_verified' and d.get('target_entry')==244889 and d.get('hp_to') and t>0: 
            mx=65230000
            if low is None and d['hp_to']<.35*mx: low=t
    low=low or l; print(p,'below 35 at',round(low,1),'end',round(l,1))
    U.update(i for t,i in c if t<low); V.update(i for t,i in c if t>=low); LU+=low; LV+=l-low
print('ours above',fmt(U,LU)); print('ours below',fmt(V,LV))
for f,p in (('kd3','rc'),('kd4','sa'),('kd4','sc'),('kd5','ta')):
    v=pickle.load(open(f+'.c.pkl','rb'))[p]
    print('--',p)
    for t,m,ft,ty,d,x,y in v['rows']:
        if m=='Tret' and 5<=t<=13 and (ft in('encounter','controller','spacing','hazard','facing')) and ty not in('melee_side_facing','order'): print(round(t,2),ft,ty,json.dumps({k:q for k,q in d.items() if q not in('',0,None,False)})[:260])
