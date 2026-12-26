"""firsthit.py ARCHIVE...: per specialization and spell, the first hits of a member other than the tank on a creature that attacks the tank and that the tank has not struck (under 0.5 % of its health by the damage times
the tank's threat factor), and how many of these creatures swung at that member within 2.5 s; only creatures with a level-90 swing of 25 % of the member's health and more."""
import sys,subprocess,collections,bisect,json
if len(sys.argv)>2:
    T=collections.Counter()
    for a in sys.argv[1:]:
        for s,sp,n,w in json.loads(subprocess.run([sys.executable,__file__,a],stdout=subprocess.PIPE,text=True).stdout): T[s,sp,'n']+=n; T[s,sp,'w']+=w
    for (s,sp,x),n in sorted(T.items(),key=lambda v:-T[v[0][0],v[0][1],'w']*1000-v[1]):
        if x=='n' and T[s,sp,'w']: print(s,sp,'first hits',n,'swung at it',T[s,sp,'w'])
    sys.exit()
from common import *
import bisect,collections,json
R=collections.Counter()
for k,(l,run,inst,s,e) in KEYS.items():
    t=guids(k,250)[0]; G=guids(k); by=collections.defaultdict(float); seen=set()
    ids={i for i,n in c.execute("select id,name from unit where guid like 'Player%'") if n==MEMBERS[t][1]}
    mh=dict(c.execute("select unit,max(max_hp) from creature_sample where run_id=? and instance_id=? and t between ? and ? group by 1",(run,inst,s,e)))
    vt=collections.defaultdict(list)
    for x,un,tg in c.execute("select t,unit,target from creature_sample where run_id=? and instance_id=? and t between ? and ? order by t",(run,inst,s,e)): vt[un].append((x,tg or 0))
    sw=collections.defaultdict(list)
    for x,g,so in c.execute(f"select t,guid,source from damage_taken where run_id=? and kind='melee' and guid in ({','.join(map(str,G))}) and t between ? and ? order by t",(run,s,e)): sw[g,so].append(x)
    for x,g,sp,tg,a in c.execute(f"select t,guid,spell,target,amount from damage_done where run_id=? and guid in ({','.join(map(str,G))}) and t between ? and ? order by t",(run,s,e)).fetchall():
        if g==t: by[tg]+=a or 0; continue
        if tg not in mh or by[tg]*8>=.005*mh[tg] or (tg,g) in seen: continue
        seen.add((tg,g)); v=vt[tg]; i=bisect.bisect_left(v,(x,-1))-1
        if i<0 or x-v[i][0]>1600 or v[i][1] not in ids: continue
        q=sw[g,tg]; j=bisect.bisect_left(q,x); R[SPEC[MEMBERS[g][2]],sp,'n']+=1; R[SPEC[MEMBERS[g][2]],sp,'w']+=j<len(q) and q[j]<=x+2500
print(json.dumps([[a,b,R[a,b,'n'],R[a,b,'w']] for a,b,x in R if x=='n']))
