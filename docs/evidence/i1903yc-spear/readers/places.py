"""places.py DB RUN: the spears aimed at each staged place (within 1 yd), what the member did, and every spear during whose cast or flight the member's place jumped faster than it can run
(a late teleport of place.py: such a spear tests nothing)."""
import bisect,collections,json,re,sqlite3,sys
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); run=int(sys.argv[2]); name=dict(c.execute('select guid,name from bot'))
P={'Shaman edge 4881.71 -4851.62':(4881.71,-4851.62),'Shaman edge 4876.00 -4852.00':(4876.,-4852.),'healer crack 4868.43 -4849.22':(4868.43,-4849.22),'healer edge 4867.33 -4852.82':(4867.33,-4852.82)}
S=collections.defaultdict(list); inst=collections.defaultdict(set); hits=collections.defaultdict(list); G=collections.defaultdict(list)
for g,i,t,x,y,z,hp in c.execute('select guid,instance_id,t,x/100.0,y/100.0,z/100.0,hp from member_sample where run_id=? and map=2825 order by t',(run,)): S[g].append((t,x,y,z,hp)); inst[i].add(g)
for g,t in c.execute('select guid,t from damage_taken where run_id=? and spell=1247030',(run,)): hits[g].append(t)
for g,t,p in c.execute("select guid,t,payload from event_row where run_id=? and type='hazard' and payload like '%1247030%' and payload like '%\"what\":\"ground\"%'",(run,)):
    d=json.loads(p); G[g].append((t,d.get('chosen')+('/'+d['own_why'] if d.get('own_why') else ''),d.get('path_yd')))
n=collections.defaultdict(collections.Counter); yd=collections.defaultdict(list); bad=collections.Counter()
for t,p in c.execute("select t,payload from event_row where run_id=? and type='hazard' and payload like '%spot_snapshot%' and payload like '%1247030%'",(run,)):
    d=json.loads(p); spots=[tuple(map(float,m)) for m in re.findall(r'spot\(([-\d.]+),([-\d.]+)\)',d['players'])]
    for x,y in spots:
        if x<4800: continue
        who=[]
        for g in inst[d['instance']]:
            i=bisect.bisect_right(S[g],(t+60,1e9))-1
            if i>=0 and t+60-S[g][i][0]<2500 and S[g][i][4]>0: who.append((((S[g][i][1]-x)**2+(S[g][i][2]-y)**2)**.5,g))
        if not who or min(who)[0]>0.6: continue
        g=min(who)[1]; r=[s for s in S[g] if t-100<=s[0]<=t+3300]
        jump=any(((b[1]-a[1])**2+(b[2]-a[2])**2)**.5>12.0*(b[0]-a[0])/1000+2.0 for a,b in zip(r,r[1:]))
        k=next((k for k,(px,py) in P.items() if ((px-x)**2+(py-y)**2)**.5<=1.0),'other places'); 
        if jump: bad[k]+=1; continue
        n[k]['spears']+=1; n[k]['struck']+=any(t+2300<=h<=t+4200 for h in hits[g])
        w=[q for q in G[g] if t-50<=q[0]<=t+3000]; n[k]['answer '+(w[0][1] if w else 'none')]+=1
        if r: yd[k].append(((r[-1][1]-x)**2+(r[-1][2]-y)**2)**.5)
for k in [*P,'other places']:
    v=sorted(yd[k]); print(k,dict(n[k]),f'yards from the point at the landing: least {v[0]:.1f} median {v[len(v)//2]:.1f}' if v else '','| left out, moved by a teleport:',bad[k])
