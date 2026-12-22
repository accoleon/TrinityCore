import sqlite3,json,sys
from collections import defaultdict,Counter
db,run,pre=sys.argv[1],int(sys.argv[2]),sys.argv[3]; W=float(sys.argv[4]) if len(sys.argv)>4 else 1.0
c=sqlite3.connect(db)
OFF={5217,102543,106839,61336,22812,102547,119582,132578,115399,115203,116705,1231411,115546,1126,768,109132,116841,5215,1850,106898,252216}
g=Counter(); tot=Counter(); n=0; reach=0; prev_next=Counter(); trace=defaultdict(Counter)
allg=[];
for (name,) in c.execute("select distinct name from e where run_id=? and name like ?",(run,pre+'%')).fetchall():
    casts=[];tg=defaultdict(set);white=set();taken=set()
    for t,ty,p in c.execute("select t,type,payload from e where run_id=? and name=? order by t",(run,name)):
        p=json.loads(p)
        if ty in('cast_verified','cast_unverified'):
            ts=t-(p.get('read_ms') or 300)
            casts.append((ts,int(p['spell']),p.get('power_before'),p.get('target_entry')))
        elif ty=='done' and p.get('target_entry'): 
            tg[t//1000].add(p['target_guid'])
            if p['kind']!='periodic' : white.add(t//1000)
        elif ty=='white': white.add(t//1000)
    casts.sort()
    gc=[x for x in casts if x[1] not in OFF]
    for a,b in zip(gc,gc[1:]):
        d=(b[0]-a[0])/1000
        if d>8 or d<.3: continue
        s=range(a[0]//1000,b[0]//1000+1)
        m=max(len(tg.get(x,())) for x in s)
        k='1' if m<=1 else '2-3' if m<=3 else '4-6' if m<=6 else '7+'
        allg.append((d,k,a[1],b[1],b[2],any(x in white for x in s)))
for k in('1','2-3','4-6','7+'):
    L=[x for x in allg if x[1]==k]
    T=sum(x[0] for x in L)
    if not L: continue
    ex=sum(max(0,x[0]-W) for x in L)
    print(f"{k:4} n={len(L)} span={T:.0f}s cpm={60*len(L)/T:.1f} excess over {W}s: {100*ex/T:.0f}%  hist",{b:sum(1 for x in L if lo<=x[0]<hi) for b,lo,hi in(('<.9',0,.9),('.9-1.1',.9,1.1),('1.1-1.3',1.1,1.3),('1.3-1.6',1.3,1.6),('1.6-2',1.6,2),('2-3',2,3),('3-5',3,5),('5-8',5,8))})
    cp=Counter(x[3] for x in L)
    print("    cpm:",{s:round(60*n/T,1) for s,n in cp.most_common(14)})
    lo=defaultdict(float)
    for x in L:
        if x[0]>W+.3:
            pb=x[4] or 0; q='E<30' if pb<30 else 'E30-49' if pb<50 else 'E50-69' if pb<70 else 'E70+'
            lo[(q)]+=x[0]-W
    print("    lost by energy at next cast:",{a:f"{100*b/T:.0f}%" for a,b in sorted(lo.items())})
    lo=defaultdict(float)
    for x in L:
        if x[0]>W+.3: lo[(x[2],x[3])]+=x[0]-W
    print("    lost by pair:",[(a,f"{100*b/T:.1f}%") for a,b in sorted(lo.items(),key=lambda z:-z[1])[:10]])
