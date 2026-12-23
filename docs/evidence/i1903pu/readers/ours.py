"""ours.py NO.SQLITE: each Frozen Tempest of the recorded keys (run 3): per player the seconds with neither a cast nor a white hit,
the outside ticks (1297749) and the pushes, inside a Snowdrift and out of one. A drift is a `ground` row's centre, a player in it
within 6.5 yd (its 5 yd and the player's reach); a position is the last row's of the player."""
import sys,sqlite3,json,math,bisect,statistics as st
from collections import defaultdict,Counter
c=sqlite3.connect('file:%s?mode=ro'%sys.argv[1],uri=True)
enc=c.execute("select id,opened_ms,ended_ms from encounter where run_id=3 and encounter_id=3208").fetchall()
T=Counter(); bossd=[]
for i,a,b in enc:
    P=[r[0] for r in c.execute("select guid from encounter_player where encounter=?",(i,))]; q=",".join(map(str,P))
    inst={}; drift={}; pos=defaultdict(list); act=defaultdict(set); acts=defaultdict(list); out=[]; push=[]; esc=Counter()
    for g,t,f,ty,p,x,y in c.execute(f"select guid,t,feature,type,payload,x,y from event where run_id=3 and guid in ({q}) and t between ? and ? and subsystem='Combat'",(a,b)):
        if x is not None: pos[g].append((t,x,y))
        if (f,ty) in(('rotation','cast'),('damage','white')): acts[g].append(t)
        if (f,ty)==('damage','taken') and '1297749' in p: out.append((g,t))
        if (f,ty)==('knockback','started'): push.append((g,t))
        if f=='avoid' and '"what":"ground"' in p and 'Snowdrift' in p:
            j=json.loads(p); k=(round(j['hazard_x']),round(j['hazard_y'])); v=drift.get(k,(t,t)); drift[k]=(min(t,v[0]),max(t,v[1]))
        if f=='avoid' and 'Snowdrift' in p: esc[json.loads(p)['what']]+=1
    casts=sorted({(t,x['caster_x'],x['caster_y']) for t,x in ((t,json.loads(p)) for t,p in c.execute(f"select t,payload from event where run_id=3 and feature='timeline' and type='enemy_cast_begin' and t between ? and ? and payload like '%1235656%'",(a,b))) if 'caster_x' in x and x['spell']==1235656 and math.hypot(x['caster_x']-pos[P[0]][0][1],x['caster_y']-pos[P[0]][0][2])<1e9})
    # every party's boss casts share the table: keep those a member's soak order answers
    mine=[r[0] for r in c.execute(f"select t from event where run_id=3 and guid in ({q}) and feature='encounter' and type='soak' and payload like '%1235656%' and t between ? and ? order by t",(a,b))]
    storms=[s for s in casts if any(-3000<m-s[0]<13000 for m in mine)]
    # the party's own cast: the one with the nearest member closest
    own=[]
    for s in storms:
        if any(any(abs(e[0]-s[0])<1500 and math.hypot(e[1]-s[1],e[2]-s[2])<45 for e in pos[g]) for g in P): own.append(s)
    for t0,bx,by in own:
        s,e=t0+4000,min(t0+12000,b)
        ds=[k for k,(u,v) in drift.items() if u<e and u>t0-60000]
        if ds: bossd.append(round(min(math.hypot(k[0]-bx,k[1]-by) for k in ds),1))
        else: bossd.append(None)
        T['storms']+=1
        for g in P:
            ts=[z[0] for z in pos[g]]
            for sec in range(s,e-999,1000):
                k=bisect.bisect_right(ts,sec+500)-1
                if k<0: continue
                _,x,y=pos[g][k]; w='in' if any(math.hypot(x-d[0],y-d[1])<=6.5 for d in ds) else 'out'
                T[w,'s']+=1
                if not any(sec<=z<sec+1000 for z in acts[g]): T[w,'idle s']+=1
                T[w,'casts']+=sum(sec<=z<sec+1000 for z in acts[g])
                T[w,'ticks']+=sum(h==g and sec<=z<sec+1000 for h,z in out)
                T[w,'pushed']+=sum(h==g and sec<=z<sec+1000 for h,z in push)
    print(i,'storms',len(own),'drifts',len(drift),'ticks',len(out),dict(esc))
print("boss to the nearest drift",bossd)
for w in('in','out'):
    n=T[w,'s']; print(w,"seconds",n,"idle share %.2f"%(T[w,'idle s']/max(1,n)),"casts and swings a second %.2f"%(T[w,'casts']/max(1,n)),"outside ticks",T[w,'ticks'],"pushes",T[w,'pushed'])
