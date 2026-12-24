from common import *
# each Glacial Tomb by the entombed member and its distance to the nearest Avatar: seconds until broken, ticks taken; ours. The logs: distance by spec
import bisect
AV=8.0
for r in [None]:
    C=defaultdict(list)
    for r in REFS:
        R=ref(r); lo,sn,hi,dd=refwin(R); A,_=R.master(); pl=R.players(); ent=lambda i:A.get(i,{}).get('gameID')
        av={(e['targetID'],e.get('targetInstance',0)) for e in dd if ent(e.get('targetID'))==241869}
        for e in R.events('Debuffs','Friendlies',sn,hi,check=False):
            if e.get('abilityGameID')==1241464 and e['type']=='applydebuff' and e['targetID'] in pl:
                t=R.fs(e['timestamp']); p=R.near(f"{e['targetID']}.0",t,2); q=[R.near(f'{a}.{b}',t,4) for a,b in av]; q=[x for x in q if x]
                if p and q: C[pl[e['targetID']]['spec']].append(min(((p[1]-x[1])**2+(p[2]-x[2])**2)**.5 for x in q))
    print('logs',{a:'n %d med %.0f beyond 8 yd %.2f'%(len(b),st.median(b),sum(x>8 for x in b)/len(b)) for a,b in sorted(C.items()) if len(b)>3})
for n,rn in SETS+[(LIVE,int(a)) for a in sys.argv[1:]]:
    C=defaultdict(list); N=defaultdict(list)
    for k in keys(n,rn):
        if not k.snow: continue
        for b,e,x,y,u in k.q("select min(begin_ms),max(end_ms),begin_x,begin_y,c.unit from creature_combat c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and u.entry=246591 and begin_ms between ? and ? group by c.unit",rn,k.inst,k.snow,k.hi):
            who=None;best=9e9
            for g,(nm,ro) in k.members.items():
                q=k.q("select x,y from member_sample where run_id=? and guid=? and t between ? and ? order by abs(t-?) limit 1",rn,g,b-1500,b+1500,b)
                if q:
                    d=((q[0][0]/100-x)**2+(q[0][1]/100-y)**2)**.5
                    if d<best: best=d;who=nm[:4]
            q=k.q("select s.x,s.y from creature_sample s join unit u on u.id=s.unit where s.run_id=? and s.instance_id=? and u.entry=241869 and s.t between ? and ? order by abs(s.t-?) limit 2",rn,k.inst,b-1500,b+1500,b)
            if not q or not who: continue
            d=min(((a/100-x)**2+(c/100-y)**2)**.5 for a,c in q)
            C[who].append(d); N['far' if d>8 else 'near'].append(((e or b)-b)/1000)
    print(n[-6:],rn,{a:'n %d med %.0f beyond 8 %.2f'%(len(b),st.median(b),sum(x>8 for x in b)/len(b)) for a,b in sorted(C.items())},'| broken after',{a:'n %d med %.1f p90 %.1f'%(len(b),st.median(b),sorted(b)[int(len(b)*.9)]) for a,b in N.items()})
