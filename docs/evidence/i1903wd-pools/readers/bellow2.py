"""bellow2.py: for each role and spec: distance to healer 3 s before, at the bellow and the most after it, the angle healer-boss-member; the logs' members and ours"""
import pickle,glob,math,collections,statistics as S,json,sys
R=[]
def ang(a,b,o):
    u=math.atan2(a[1]-o[1],a[0]-o[0])-math.atan2(b[1]-o[1],b[0]-o[0]); return abs((math.degrees(u)+180)%360-180)
for f in sorted(glob.glob('logs/*.pkl')):
    d=pickle.load(open(f,'rb')); pl=d['players']; act=d['actors']
    tr={p:sorted((s[0],s[2],-s[1]) for s in d['pos'].get(f'{p}.0',[])) for p in pl}
    boss=[k for k in d['pos'] if act.get(int(k.split('.')[0]) if k.split('.')[0].isdigit() else -1,('',))[0]=='The Hoardmonger']
    bt=sorted((s[0],s[2],-s[1]) for k in boss for s in d['pos'][k])
    def lin(T,t,gap=4):
        a=max((q for q in T if q[0]<=t),default=None); b=min((q for q in T if q[0]>t),default=None)
        if not a or not b or b[0]-a[0]>gap: return a[1:] if a and t-a[0]<1.5 else None
        u=(t-a[0])/(b[0]-a[0]); return (a[1]+u*(b[1]-a[1]),a[2]+u*(b[2]-a[2]))
    heal=[p for p in pl if pl[p]['role']=='healer'][0]; tank=[p for p in pl if pl[p]['role']=='tank'][0]
    for e in d['EnemyCasts']:
        if e['type']!='cast' or e['abilityGameID']!=1235125: continue
        t=e['t']; o=lin(bt,t,8)
        if not o: continue
        for p in pl:
            if p==heal: continue
            a3,a0,h3,h0=lin(tr[p],t-3),lin(tr[p],t),lin(tr[heal],t-3),lin(tr[heal],t)
            mx=[math.dist(x,y) for s in range(3,24) if (x:=lin(tr[p],t+s/4)) and (y:=lin(tr[heal],t+s/4))]
            if a0 and h0: R.append(dict(role=pl[p]['role'],spec=pl[p]['spec'],d3=math.dist(a3,h3) if a3 and h3 else None,d0=math.dist(a0,h0),ang=ang(a0,h0,o),mx=max(mx,default=None),bossd=math.dist(a0,o),bh=math.dist(h0,o),spread=None,rid=d['rid'],t=t,o=o))
q=lambda v:(len(v),*[round(x,1) for x in(S.quantiles(v,n=10)[0],S.median(v),S.quantiles(v,n=10)[8],max(v))]) if len(v)>2 else [round(x) for x in v]
def show(R,key):
    for s in sorted({r[key] for r in R}):
        v=[r for r in R if r[key]==s]
        if len(v)<6: continue
        print(f'{s:26}','3 s before',q([r['d3'] for r in v if r['d3'] is not None]),'at',q([r['d0'] for r in v]),'angle',q([r['ang'] for r in v]),'boss yd',q([r['bossd'] for r in v]),'most after',q([r['mx'] for r in v if r['mx']]))
print('p10, median, p90, max'); show(R,'role'); show(R,'spec')
print('healer to boss',q([r['bh'] for r in R])); print('bellow places',collections.Counter((round(r['o'][0]/5)*5,round(r['o'][1]/5)*5) for r in R).most_common(6))
