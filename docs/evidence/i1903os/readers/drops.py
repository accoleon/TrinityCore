"""The drops of Loa Speaker Nanea's Earthquake 1296722: yards between two bearers' own places as the cast ends and from each to the nearest other
member, how each place was chosen, the first hits of 1247366 in the 3 s after. drops.py DB RUN"""
import json,math,sqlite3,statistics as S,sys
from collections import Counter
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); run=int(sys.argv[2]); A=[]; N=[]; chosen=Counter(); hits=0; casts=0; close=[]
for k,i,s in c.execute('select id,instance_id,started_ms from keystone_run where run_id=? order by id',(run,)).fetchall():
    M={g:n for g,n in c.execute('select guid,name from keystone_member where keystone_run=?',(k,))}
    ev=[(t,g,ty,json.loads(p)) for t,g,ty,p in c.execute("select t,guid,type,payload from event_row where run_id=? and instance_id=? and payload like '%1296722%' order by t",(run,i))]
    for g,p in [(g,p) for t,g,ty,p in ev if ty=='hazard' and p.get('what') in('carried','carried_no_spot')]: chosen[p.get('chosen') or p['what']]+=1
    # the row of a creature's cast carries its instance in the payload
    for T in [t for t,p in c.execute("select t,payload from event_row where run_id=? and type='enemy_cast' and payload like '%\"spell\":1296722,%'",(run,)) if json.loads(p).get('instance_id')==i]:
        casts+=1; P={}
        for g in M:
            r=c.execute('select x/100.0,y/100.0 from member_sample where run_id=? and guid=? and t between ? and ? order by abs(t-?) limit 1',(run,g,T-1200,T+1200,T)).fetchone()
            if r: P[g]=r
        B={g for t,g,ty,p in ev if ty=='hazard' and str(p.get('what')).startswith('carried') and T-4500<t<T+600 and g in P}
        d=lambda a,b: math.dist(P[a],P[b]); B=sorted(B)
        for a in range(len(B)):
            for b in B[a+1:]:
                A.append(d(B[a],b)); 
                if A[-1]<11.5: close.append((M[B[a]][-2:],round((T-s)/1000,1),round(A[-1],1)))
            o=[d(B[a],x) for x in P if x!=B[a]]; o and N.append(min(o))
    hits+=c.execute('select count(*) from damage_taken where run_id=? and instance_id=? and spell=1247366',(run,i)).fetchone()[0]
f=lambda v: f'{len(v)}: median {S.median(v):.1f}, least {min(v):.1f}' if v else 'none'
print('casts',casts,'| two bearers apart, yd',f(A),'| bearer to the nearest member, yd',f(N),'| under 11.5 yd:',close); print('places chosen',dict(chosen),'| ticks of 1247366',hits)
