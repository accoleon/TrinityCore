# how far the tank stands from each mushroom of ours, at the soaker's touch
import sys,json,collections,bisect,numpy as np; sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903fj/tree/docs/evidence/i1903ev')
import hoardlib as h
con,runs=h.connect('dj.sqlite:8,9'); d=[]; sp=collections.Counter()
for p in h.pulls(con,runs):
  al=p['start']+1000*min([a for a,_,_ in p['deaths']] or [1e9]); br=[g for g,s in p['members'].items() if s=='Brew'][0]
  XY=con.execute("select t,x,y from event where guid=? and t between ? and ? order by t",(br,p['start'],p['end'])).fetchall(); T=[r[0] for r in XY]
  for g,s in p['members'].items():
    for t,x,y,pl in con.execute("select t,x,y,payload from event where guid=? and t between ? and ? and subsystem='Combat' and feature='damage' and type='taken' and payload like '%1234846%'",(g,p['start'],min(al,p['end']))):
      pass
    for t,x,y,pl in con.execute("select t,x,y,payload from event where t between ? and ? and guid=? and subsystem='Combat' and feature='dispel' and type='applied' and payload like '%1234846%'",(p['start'],min(al,p['end']),g)):
      i=bisect.bisect(T,t)-1
      if s!='Brew' and i>=0: d.append(((XY[i][1]-x)**2+(XY[i][2]-y)**2)**.5)
      sp[s]+=1
d=np.array(d); print(len(d),sp,'tank within 12 yd',(d<=12).mean().round(2),'20 yd',(d<=20).mean().round(2),'30',(d<=30).mean().round(2),np.percentile(d,[25,50,75]).round())
