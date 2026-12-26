"""logpool.py: every pool use of the stored logs: user in the pool's reach without a cast for 6 s or more; tank's distance, creatures first struck during it, blows on the user, seconds from its end to the boss"""
import pickle,glob,math,collections,statistics as S,sys
POOL={458:(4219.1,-5087.8),498:(4248.1,-5169.5)}
sev=collections.Counter(); rows=[]
for f in sorted(glob.glob('logs/*.pkl')):
    d=pickle.load(open(f,'rb')); pl=d['players']; b0=d['boss'][0]; act=d['actors']; n=lambda a:act.get(a,('?',))[0]
    tr={p:[(s[0],s[2],-s[1],s[4]) for s in d['pos'].get(f'{p}.0',[])] for p in pl}
    def at(p,t,tol=6):
        q=min(tr[p],key=lambda q:abs(q[0]-t),default=None); return q if q and abs(q[0]-t)<=tol else None
    tank=[p for p in pl if pl[p]['role']=='tank'][0]; heal=[p for p in pl if pl[p]['role']=='healer'][0]
    first={}
    for e in d['DamageDone']:
        k=(e.get('targetID'),e.get('targetInstance',0))
        if k[0] in pl or act.get(k[0],(0,0,''))[2]=='Player': continue
        if k not in first or e['t']<first[k][0]: first[k]=(e['t'],n(k[0]))
    for e in d['DamageTaken']:
        k=(e.get('sourceID'),e.get('sourceInstance',0))
        if k[0] in pl or k[0] in(-1,None): continue
        if k not in first or e['t']<first[k][0]: first[k]=(e['t'],n(k[0]))
    casts=collections.defaultdict(list)
    for e in d['Casts']: casts[e.get('sourceID')].append(e['t'])
    hits=sorted(e['t'] for e in d['DamageDone'] if e.get('sourceID')==tank and not e.get('tick'))
    for pid,(x,y) in POOL.items():
        best=None
        for w in pl:
            c=sorted(casts[w])
            for q in tr[w]:
                if 20<q[0]<b0 and math.hypot(q[1]-x,q[2]-y)<16:
                    a=max((t for t in c if t<=q[0]),default=0); b=min((t for t in c if t>q[0]),default=b0)
                    if b-a>=6 and(not best or b-a>best[1]-best[0]): best=(a,b,w,q[0])
        if not best: sev['pool none']+=1; continue
        a,b,w,tq=best; ws=[q for q in tr[w] if a<=q[0]<=b]
        dt=[]
        for q in ws:
            z=at(tank,q[0],3); 
            if z: dt.append(math.hypot(z[1]-x,z[2]-y))
        new=[(round(t-a,1),nm) for t,nm in sorted(first.values()) if a-1<=t<=b]
        late=[(round(t-b,1),nm) for t,nm in sorted(first.values()) if b<t<=b0+1 and nm!='The Hoardmonger']
        fight=any(a<=t<=b for t in hits); struck=sum(1 for e in d['DamageTaken'] if e.get('targetID')==w and a<=e['t']<=b and not e.get('tick'))
        rows.append((d['rid'],pid,pl[w]['spec'],round(a,1),round(b-a,1),round(min(dt)) if dt else None,fight,struck,new,late[:3],round(b0-b,1)))
for r in rows: print(*r)
print(sev,len(rows),'tank strikes meanwhile',sum(r[6] for r in rows),'user struck',sum(r[7]>0 for r in rows),'new creature drawn meanwhile',sum(bool(r[8]) for r in rows))
print('of those with the tank within 40 yd', sum(1 for r in rows if r[5] is not None and r[5]<=40), 'fighting',sum(1 for r in rows if r[5] is not None and r[5]<=40 and r[6]))
