"""kb4.py: ours: after each Hearty Bellow: how far each member is thrown, and the seconds until a melee dealer's next strike or cast"""
import sqlite3,json,math,collections as C,sys
sys.argv=['x']
from cause import *
r,o=pickle.load(open('gaps.pkl','rb')); 
back=C.defaultdict(list); th=C.defaultdict(list); used=C.Counter(); idl=C.Counter(); ab=C.Counter()
for x in o:
    if x['sec']!='The Hoardmonger' or x['spec']=='Subtlety': continue
    P=x['dpos']
    # throws: the member moves over 11 yd/s away for over 8 yd
    L=[]
    for q in P:
        pass
    d=sqlite3.connect(f"file:{x['run'][:2]}.sqlite?mode=ro",uri=True)
    rows=d.execute("select distinct t from event where run_id=? and t between ? and ? and type='entry' and feature='timeline' and payload like '%\"removed\"%Hearty Bellow%cast_bar%' and payload like ?",(int(x['run'][2:]),x['t0']+x['lo']*1000,x['t0']+x['hi']*1000,'%"party":%')).fetchall() if False else []
    x['x']=1
ev=C.defaultdict(list)
for db in('ks','ky'):
    d=sqlite3.connect(f"file:{db}.sqlite?mode=ro",uri=True)
    for run,t,p in d.execute("select run_id,t,payload from event where feature='timeline' and type='entry' and payload like '%Hearty Bellow%' and payload like '%\"removed\"%' and payload like '%cast_bar%'"):
        q=json.loads(p)
        if q['land_ms']<400: ev[db+str(run),q['party']].append(t+q['land_ms'])
print({k:len(v) for k,v in ev.items()})
# map party number to suffix by the group field
pn={}
for x in o:
    for t,k,p,_,_ in x['ev']:
        if k=='controller.order' and '"party":' in p: pn[x['run'],x['party']]=json.loads(p)['party']; break
seen=set()
for x in o:
    if x['sec']!='The Hoardmonger' or x['spec']=='Subtlety': continue
    for t0 in ev.get((x['run'],pn.get((x['run'],x['party']))),[]):
        t=(t0-x['t0'])/1000
        if not x['lo']<=t<=x['hi']-8: continue
        M=[q for q in x['dpos'] if t-1.5<=q[0]<=t+6]; b=[q for q in M if q[0]<=t+.05]
        if not b: continue
        s=b[-1]; pk=max(((math.dist(m[1:],s[1:]),round(m[0]-t,1)) for m in M if t<m[0]<=t+3),default=(0,0)); th[x['spec']].append((round(pk[0]),pk[1]))
        g=sum(max(0,min(q,t+8)-max(p,t)) for p,q in x['gaps']); idl[x['spec']]+=g; ab[x['spec']]+=1
        sw=next((w for w in x['swings'] if w>t+.6),t+15)-t; back[x['spec']].append(round(sw,1))
        for u,k,p,_,_ in x['ev']:
            if k=='encounter.move_ability' and t<=u<=t+4:
                d=json.loads(p); used[x['spec'],d['name'],d['result'],round(u-t)]+=1
for s in th: print(s,len(th[s]),'thrown yd (at s)',sorted(th[s])[::max(1,len(th[s])//12)],'idle s in 8 s after: %.1f'%(idl[s]/ab[s]),'next swing',sorted(back[s])[::max(1,len(back[s])//10)])
print(used.most_common(30))
