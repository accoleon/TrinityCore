"""clock.py DB RUN SUFFIXES: seconds of each party's window in one class each: recovery (not fighting, a wipe detected to its resume), route fight (a member deals or takes damage, gaps to 3 s joined, and the stretch
holds or follows within 20 s a `pull.pull pulling`, a `pull.chain begin` or a boss encounter), fight nobody ordered (any other fight), walking (the tank moved over 2 yd since the second before), waiting."""
import sqlite3,sys,json,collections as C,math,statistics as st
db,R,sfx=sys.argv[1],int(sys.argv[2]),sys.argv[3].split()
c=sqlite3.connect(f"file:{db}?mode=ro",uri=True); n=dict(c.execute("select guid,name from bot")); tot=C.defaultdict(list)
K={}
for t,g,p in c.execute("select t,guid,payload from event where run_id=? and feature='run' and type='keystone' order by t",(R,)):
    d=json.loads(p)
    if d['result']=='running' and g in n: K.setdefault(n[g][-2:],(t,d['instance_id']))
print("| party | window s | route fight | fight nobody ordered | walking | waiting | recovery |")
for s in sfx:
    t0,inst=K[s]; M=[g for g,x in n.items() if x[-2:]==s and x[:4] in('Viad','Kuko','Tufl','Tret','Saed')]; q=",".join(map(str,M)); tank=next(g for g in M if n[g].startswith('Viad'))
    E=c.execute(f"select (t-?)/1000.0,feature||'.'||type,case when feature='damage' then '' else payload end,guid from event where run_id=? and guid in ({q}) and t>=? and ((feature='damage' and type in('done','taken','white')) or (feature='wipe' and type='wipe') or (feature='recovery' and type='resume') or (feature='pull' and type in('pull','chain')) or (feature='run' and type='keystone_complete')) order by t",(t0,R,t0)).fetchall()
    wipes=[]
    for t,k,p,g in E:
        if k=='wipe.wipe' and '"detected"' in p and (not wipes or t-wipes[-1]>5): wipes.append(t)
    last=max(t for t,k,p,g in E if k.startswith('damage')); end=min([2500,last]+([wipes[2]+15] if len(wipes)>2 else []))
    fights=[]
    for t,k,p,g in E:
        if k.startswith('damage') and t<=end:
            if fights and t-fights[-1][1]<=3: fights[-1][1]=t
            else: fights.append([t,t])
    order=[t for t,k,p,g in E if (k=='pull.pull' and '"pulling"' in p) or (k=='pull.chain' and '"result":"begin"' in p)]
    boss=[((o-t0)/1000,((z or o)-t0)/1000) for o,z in c.execute("select opened_ms,ended_ms from encounter where run_id=? and instance_id=? and opened_ms>=?",(R,inst,t0))]
    cls={}
    for a,b in fights:
        route=any(a-20<=o<=b for o in order) or any(x<=b and y>=a for x,y in boss)
        for i in range(int(a),int(b)+1): cls[i]='route' if route else 'unordered'
    res=[t for t,k,p,g in E if k=='recovery.resume' and '"wipe":true' in p]
    for w in wipes:
        r=next((x for x in res if x>w),end)
        for i in range(int(w),int(min(r,end))): 
            if i not in cls: cls[i]='recovery'
    pos=c.execute("select (t-?)/1000.0,x,y from event where run_id=? and guid=? and t>=? and x is not null order by t",(t0,R,tank,t0)).fetchall()
    at={}
    for t,x,y in pos: at[int(t)]=(x,y)
    prev=None; cnt=C.Counter()
    for i in range(int(end)):
        cur=at.get(i,prev)
        k=cls.get(i) or ('walking' if prev and cur and 2<math.dist(prev,cur)<60 else 'waiting')
        cnt[k]+=1; prev=cur
    row=[int(end)]+[cnt[k] for k in('route','unordered','walking','waiting','recovery')]
    print("| "+s+" | "+" | ".join(map(str,row))+" |")
    for j,v in enumerate(row): tot[(s[0],j)].append(v)
for lv in sorted({a for a,b in tot}):
    print("| median "+lv+" | "+" | ".join("%.0f"%st.median(tot[(lv,j)]) for j in range(6))+" |")
