import pickle,json,collections,bisect,sys,numpy as np; sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903fj/tree/docs/evidence/i1903ev')
import hoardlib as h
O=pickle.load(open('ours.pkl','rb')); con,_=h.connect('dj.sqlite:8,9'); P={p['id']:p for p in h.pulls(con,[8,9])}; SP=['Resto','Feral','Arms','Outlaw']; D={1064,77472,61295,73685}
why=collections.Counter(); tot=0; what=collections.Counter()
for q,z in O:
  p=P[q['id']]; g={s:a for a,s in p['members'].items()}; tr={}
  for s in SP:
    R=con.execute("select t,x,y from event where guid=? and t between ? and ? order by t",(g[s],p['start'],p['end'])).fetchall(); tr[s]=([r[0] for r in R],R)
  pos=lambda s,t: tr[s][1][max(0,bisect.bisect(tr[s][0],p['start']+t*1000)-1)][1:]
  hp=z['hp']; H=[(t,m,sp,a) for t,m,sp,a,src,_ in z['heals'] if src=='Resto' and sp in D and a>60e3]
  cs=[]
  for t,pl in con.execute("select t,payload from event where guid=? and t between ? and ? and subsystem='Combat' and feature='rotation' and type in ('cast_verified','cast_unverified')",(g['Resto'],p['start'],p['end'])):
    d=json.loads(pl); cs.append(((t-p['start'])/1e3,d['spell'],d.get('why','')[:20]))
  for m in range(4):
    low=1-hp[:,m]>=.45
    for s in np.where(low[1:]&~low[:-1])[0]+1:
      tot+=1; t=s/10
      if any(mm==m and t<=a<t+5 for a,mm,*_ in H): continue
      a,b=pos('Resto',t),pos(SP[m],t); dist=((a[0]-b[0])**2+(a[1]-b[1])**2)**.5; b2=pos('Resto',t+1.5); mv=((a[0]-b2[0])**2+(a[1]-b2[1])**2)**.5
      others=(1-hp[s]>=.45).sum()-1; rec=1-hp[min(s+30,len(hp)-1),m]<.45; short=len(hp)-s<50
      k='pull ends within 5 s (a death)' if short else 'beyond 40 yd' if dist>40 else 'back over 55% within 3 s without one' if rec else f'another member low too' if others else 'alone low, healer moving' if mv>4 else 'alone low, healer standing'
      why[k]+=1
      if k.startswith('alone') or k.startswith('another'): 
        for c in cs:
          if t<=c[0]<t+3: what[k,c[1],c[2]]+=1
print(tot,sum(why.values()),why.most_common()); print(what.most_common(16))
