"""logbellow.py: every Hearty Bellow of the stored logs: how far each player is thrown, the distances to boss and healer before, the largest distance to the healer after, the second it is back within 40 yd, and what was cast in the 5 s after"""
import pickle,glob,math,collections,statistics as S,json,sys
R=[];C=collections.Counter();B=collections.Counter()
for f in sorted(glob.glob('logs/*.pkl')):
    d=pickle.load(open(f,'rb')); pl=d['players']; act=d['actors']; ab=d['ab']
    tr={p:sorted((s[0],s[2],-s[1],s[4],s[5]) for s in d['pos'].get(f'{p}.0',[])) for p in pl}
    boss=[k for k in d['pos'] if act.get(int(k.split('.')[0]) if k.split('.')[0].isdigit() else -1,('',))[0]=='The Hoardmonger']
    bt=sorted((s[0],s[2],-s[1]) for k in boss for s in d['pos'][k])
    def at(T,t,tol):
        q=min(T,key=lambda q:abs(q[0]-t),default=None); return q if q and abs(q[0]-t)<=tol else None
    def lin(T,t):
        a=max((q for q in T if q[0]<=t),default=None,key=lambda q:q[0]); b=min((q for q in T if q[0]>t),default=None,key=lambda q:q[0])
        if not a or not b or b[0]-a[0]>3: return None
        u=(t-a[0])/(b[0]-a[0]); return (a[1]+u*(b[1]-a[1]),a[2]+u*(b[2]-a[2]))
    heal=[p for p in pl if pl[p]['role']=='healer'][0]
    for e in d['EnemyCasts']:
        if e['type']!='cast' or e['abilityGameID']!=1235125: continue
        t=e['t']; bo=at(bt,t,4)
        for p in pl:
            pre=max((q for q in tr[p] if t-1.2<=q[0]<=t+.05),default=None,key=lambda q:q[0]); post=min((q for q in tr[p] if t+1.0<=q[0]<=t+2),default=None,key=lambda q:q[0])
            row=dict(rid=d['rid'],t=round(t,2),spec=pl[p]['spec'],role=pl[p]['role'],thrown=math.dist(pre[1:3],post[1:3]) if pre and post else None,post_s=post and round(post[0]-t,2),
                boss=math.dist(pre[1:3],bo[1:3]) if pre and bo else None, away=None)
            if pre and post and bo: row['away']=math.dist(post[1:3],bo[1:3])-math.dist(pre[1:3],bo[1:3])
            if p!=heal:
                ds=[(s/4,math.dist(x,y)) for s in range(-4,49) if (x:=lin(tr[p],t+s/4)) and (y:=lin(tr[heal],t+s/4))]
                row['pre_h']=next((v for s,v in ds if s>=-1),None); row['max_h']=max((v for s,v in ds if 0<=s<=6),default=None)
                out=[s for s,v in ds if s>=0 and v>40]; row['back']=0 if ds and not out else next((s for s,v in ds if s>out[0] and v<=40),None) if out else None
                row['back25']=None
            row['c5']=[(round(c['t']-t,1),ab.get(c['abilityGameID'])) for c in d['Casts'] if c.get('sourceID')==p and t-4<=c['t']<=t+5 and c['type']=='cast' and c['abilityGameID']!=1]
            R.append(row)
json.dump(R,open('logbellow.json','w'))
q=lambda v:(len(v),*[round(x,1) for x in(S.median(v),*S.quantiles(v,n=10)[::8],max(v))]) if len(v)>2 else v
T=[r for r in R if r['thrown'] is not None]
print('bellows',len({(r['rid'],r['t']) for r in R}),'logs',len({r['rid'] for r in R}),'n, median, p10, p90, max')
print('thrown all',q([r['thrown'] for r in T])); 
for lo,hi in((1.0,1.2),(1.2,1.4),(1.4,2)): print('  post sample',lo,hi,q([r['thrown'] for r in T if lo<=r['post_s']<hi]))
for role in('tank','healer','dps'): print(role,'boss distance before',q([r['boss'] for r in R if r['role']==role and r['boss'] is not None]),'thrown',q([r['thrown'] for r in T if r['role']==role]),'less than 12 yd',sum(r['thrown']<12 for r in T if r['role']==role))
H=[r for r in R if r['role']!='healer']
print('to healer before',q([r['pre_h'] for r in H if r.get('pre_h') is not None]),'largest in 6 s',q([r['max_h'] for r in H if r.get('max_h') is not None]),'over 40:',sum((r.get('max_h') or 0)>40 for r in H))
print('seconds back',[round(r['back'],1) for r in H if r.get('back')],'median of those',S.median([r['back'] for r in H if r.get('back')] or [0]))
ev=collections.defaultdict(list)
for r in H:
    if r.get('back') is not None: ev[r['rid'],r['t']].append(r['back'])
print('per bellow: seconds until all are in reach: median',S.median([max(v) for v in ev.values()]),sorted(max(v) for v in ev.values())[-15:])
for role in('tank','healer','dps'):
    c0,c1=collections.Counter(),collections.Counter()
    for r in R:
        if r['role']==role:
            c0.update({n for s,n in r['c5'] if s<0.2}); c1.update({n for s,n in r['c5'] if s>=0.2})
    N=sum(r['role']==role for r in R); print(role,N,'4 s before:',c0.most_common(22)); print('   5 s after:',c1.most_common(26))
