"""spears.py DB RUN [PLACELOG]: each Poison Spear Volley cast on the deck, the member each spear was aimed at (its place in the last sample before the cast, within 0.6 yd), whether it was
struck, how far it stood from the point as the spears landed, and what refused it. Edge: aimed at a place within 3 yd of the deck's north edge."""
import bisect,collections,json,re,sqlite3,sys
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); run=int(sys.argv[2])
name=dict(c.execute('select guid,name from bot')); S=collections.defaultdict(list); inst=collections.defaultdict(set)
for g,i,t,x,y,z,hp in c.execute('select guid,instance_id,t,x/100.0,y/100.0,z/100.0,hp from member_sample where run_id=? and map=2825 order by t',(run,)): S[g].append((t,x,y,z,hp)); inst[i].add(g)
hits=collections.defaultdict(list)
for g,t,h,k in c.execute('select guid,t,health_removed,killed from damage_taken where run_id=? and spell=1247030',(run,)): hits[g].append((t,h,k))
def edge(x,y): return 4862<x<4886.5 and y>-4854.7
def at(g,t):
    r=S[g]; i=bisect.bisect_right(r,(t,1e9))-1; return r[i] if i>=0 and t-r[i][0]<2500 else None
casts=0; n=collections.Counter(); far=collections.defaultdict(list); rows=[]
for t,p in c.execute("select t,payload from event_row where run_id=? and type='hazard' and payload like '%spot_snapshot%' and payload like '%1247030%' order by t",(run,)):
    d=json.loads(p); spots=[tuple(map(float,m)) for m in re.findall(r'spot\(([-\d.]+),([-\d.]+)\)',d['players'])]
    if not spots or spots[0][0]<4800: continue
    casts+=1; land=t+3000
    for x,y in spots:
        who=[(((a[1]-x)**2+(a[2]-y)**2)**.5,g) for g in inst[d['instance']] if (a:=at(g,t+60)) and a[4]>0]
        if not who or min(who)[0]>0.6: n['no member matched']+=1; continue
        g=min(who)[1]; kind='edge' if edge(x,y) else 'elsewhere'; n[kind]+=1
        now=at(g,land); hit=[h for h in hits[g] if t+2300<=h[0]<=t+4200]; lowest=min((s[3] for s in S[g] if t<=s[0]<=t+5000),default=0); off=now and ((now[1]-x)**2+(now[2]-y)**2)**.5
        if now: far[kind].append(off)
        if lowest<-57.5: n[kind+' below the deck']+=1; rows.append(('below',t,name[g],x,y,round(lowest,1)))
        if hit: n[kind+' struck']+=1; rows.append(('struck',t,name[g],x,y,hit[0][1],'died' if any(h[2] for h in hit) else '', f'{off:.1f} yd from the point' if now else 'no sample'))
print('casts on the deck',casts); [print(f'  {k}: {v}') for k,v in sorted(n.items())]
for k,v in far.items(): v.sort(); print(f'  {k}: yards from the point as the spears land: least {v[0]:.1f}, median {v[len(v)//2]:.1f}')
for r in rows: print(*r)
print('refusals (step_back escape_too_far, no_spot) for this spell:')
for t,g,p in c.execute("select t,guid,payload from event_row where run_id=? and type in ('step_back','hazard') and (payload like '%escape_too_far%' or payload like '%no_spot%') order by t",(run,)):
    d=json.loads(p); a=at(g,t); keys=('safe','relaxed_safe','rejected_move','rejected_path','cut_off','rejected_long','rejected_floor','rejected_los','rejected_late','rejected_strike','path_type')
    if d.get('what') in('escape_too_far','no_spot'): print(' ',t,name.get(g),d.get('spell'),a and a[1:4],{k:d.get(k) for k in keys})
print('ground rows:',dict(collections.Counter((json.loads(p).get('chosen'),json.loads(p).get('close')) for p, in c.execute("select payload from event_row where run_id=? and type='hazard' and payload like '%1247030%' and payload like '%\"what\":\"ground\"%'",(run,)))))
print('falls on the map by cause:',dict(c.execute("select json_extract(payload,'$.why')||' over water '||json_extract(payload,'$.over_water'),count(*) from event_row where run_id=? and type='fall' and map=2825 group by 1",(run,)).fetchall()))
low=[(name[g],s) for g,r in S.items() for s in r if s[4]>0 and 4858<s[1]<4890 and -4862<s[2]<-4843 and s[3]<-57.5]
print('members alive below the deck (samples, members):',len(low),len({n for n,_ in low}))
if len(sys.argv)>3:
    P=[json.loads(l) for l in open(sys.argv[3])]; print('places taken',len(P),'teleport calls that failed',sum(p['rc']!=0 for p in P),'median s a call',sorted((p['done']-p['t'])/1000 for p in P)[len(P)//2] if P else '-')
