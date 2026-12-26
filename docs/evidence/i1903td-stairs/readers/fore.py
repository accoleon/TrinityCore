import pickle,sys
from collections import Counter,defaultdict
tot=defaultdict(lambda:[0,0,0,0]); fcAll=[]
for f in sys.argv[1:]:
    d=pickle.load(open(f,'rb')); a,b=d['a'],d['b']; m='Arms'
    mh=max(q[4] for q in d['pos'][m])
    fc=[(t,p) for t,mm,ff,y,p in d['rows'] if mm==m and y=='defensive_forecast']
    for q in d['taken']:
        if q[1]!=m or not a<=q[0]<=b: continue
        v=100*(q[4]+q[5])/mh
        if v<20: continue
        pre=[p['ahead_3s_pct'] for t,p in fc if q[0]-3<=t<=q[0]-.1]
        r=tot[q[2]]; r[0]+=1; r[1]+=bool(pre); r[2]+=bool(pre) and max(pre)>=20; r[3]+=bool(pre) and max(pre)>=40
    for t,p in fc:
        if a<=t<=b:
            got=sum(100*(q[4]+q[5])/mh for q in d['taken'] if q[1]==m and t<=q[0]<=t+3)
            fcAll.append((p['ahead_3s_pct'],got))
print('ability strikes>=20 / a forecast in the 3 s before / ahead3>=20 / >=40')
for k,v in sorted(tot.items(),key=lambda x:-x[1][0]): print(k,v)
for lo,hi in((0,1),(1,20),(20,40),(40,80),(80,999)):
    x=[g for p,g in fcAll if lo<=p<hi]
    if x: print('forecast',lo,hi,'n',len(x),'came mean',round(sum(x)/len(x)),'>=20:',round(sum(g>=20 for g in x)/len(x),2),'>=40:',round(sum(g>=40 for g in x)/len(x),2))
