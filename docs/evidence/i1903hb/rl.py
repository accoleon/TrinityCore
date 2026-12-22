"""rl.py RUN...: reference tank second by second round its first gather (world coordinates)"""
import sys; sys.path.insert(0,'/tmp/gm')
from reflib import *
import math
HT={0:'miss',1:'hit',2:'crit',4:'block',7:'dodge',8:'parry',10:'immune',14:'resist'}
def load(x):
    r=ref(x);act,ab=r.master();pl=r.players();tk=[p for p,i in pl.items() if i['role']=='tank'][0]
    df=r.events("DamageTaken","Friendlies",check=False);de=r.events("DamageTaken","Enemies",check=False);ca=r.events("Casts","Friendlies",check=False);ce=r.events("Casts","Enemies",check=False)
    h=r.events("Healing","Friendlies",check=False)
    own=lambda a: act.get(a,{}).get('petOwner') or a
    t0=[e['timestamp'] for e in de if own(e.get('sourceID')) in pl][0]
    return r,act,ab,pl,tk,df,de,ca,ce,h,own,t0
if __name__=='__main__':
  for x in sys.argv[1:]:
    r,act,ab,pl,tk,df,de,ca,ce,h,own,t0=load(x)
    pos=r.positions()
    P=[(p[0]-r.fs(t0),p[2],-p[1],p[4],p[5]) for p in pos.get(f'{tk}.0',[])]
    print('=====',x,RUNS[x],pl[tk],'t0 fight %.1f'%r.fs(t0))
    first={}
    for e in sorted(df+de+ce,key=lambda e:e['timestamp']):
        for s in('source','target'):
            k=(e.get(s+'ID'),e.get(s+'Instance') or 1)
            if own(k[0]) in pl or act.get(k[0],{}).get('type')=='Player' or not act.get(k[0],{}).get('gameID') or k in first: continue
            first[k]=((e['timestamp']-t0)/1000,ab.get(e.get('abilityGameID')),own(e.get('sourceID'))==tk or e.get('targetID')==tk)
    prev=None
    for i in range(-12,30):
        w=lambda e:i<=(e['timestamp']-t0)/1000<i+1
        yd=0
        for p in P:
            if i<=p[0]<i+1:
                if prev: yd+=math.dist(prev,p[1:3])
                prev=p[1:3];hp=(p[3],p[4])
        sw=[e for e in df if e.get('targetID')==tk and w(e)]
        me=[e for e in sw if e['abilityGameID']==1]
        print('%3d (%6.0f,%6.0f) %5.1fyd hp%3.0f swings %d %s lost %.0fk | %s | %s'%(i,*(prev or (0,0)),yd,100*hp[0]/max(1,hp[1]) if prev else 0,len(me),dict(Counter(HT.get(e['hitType'],e['hitType']) for e in me)),sum(e.get('amount',0) for e in sw)/1e3,
          ' '.join('%s%s:%s%s'%(act[k[0]]['name'][:12],k[1],str(v[1])[:14],'' if v[2] else '*') for k,v in first.items() if i<=v[0]<i+1),
          ' '.join(str(ab.get(e['abilityGameID'])) for e in ca if e['sourceID']==tk and w(e) and e['type']=='cast' and e['abilityGameID']!=1)))
