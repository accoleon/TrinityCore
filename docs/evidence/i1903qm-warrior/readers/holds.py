from lib import *
# walk_hold episodes: length, health lost, distance tank grew; per spec
R=[]
for p in OURS:
  for d,rn,i,st,en,m in keys(p):
    sp={g:x for g,x,_,_ in m}; tk=next(g for g,_,r,_ in m if r=='tank')
    for g in sp:
        ev=[(t,json.loads(pl)) for t,pl in d.execute("select t,payload from event_row where run_id=? and guid=? and type='hazard' and payload like '%walk_hold%' and t between ? and ? order by t",(rn,g,st,en))]
        ep=[]
        for t,j in ev:
            if ep and t-ep[-1][1]<3000: ep[-1][1]=t; ep[-1][2]=max(ep[-1][2],j.get('held_ms',0)); ep[-1][4].add(j['caller'])
            else: ep.append([t,t,j.get('held_ms',0),j,{j['caller']}])
        for a,b,h,j,c in ep:
            pos=lambda q,t:d.execute('select x/100.0,y/100.0,hp*100.0/max_hp from member_sample where run_id=? and guid=? and t between ? and ? order by abs(t-?) limit 1',(rn,q,t-900,t+900,t)).fetchone()
            P,T=pos(g,b),pos(tk,b); 
            R.append((h/1000,p,i,round((a-st)/1000),sp[g],sorted(c),round(math.hypot(P[0]-T[0],P[1]-T[1])) if P and T else None,P and round(P[2])))
R.sort(reverse=True,key=lambda r:r[0]); print('episodes',len(R),'over 3 s',sum(r[0]>3 for r in R),'over 6 s',sum(r[0]>6 for r in R)); print(C.Counter((r[4],r[5][0]) for r in R if r[0]>3).most_common(12))
for r in R[:22]: print(r)
