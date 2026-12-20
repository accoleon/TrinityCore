import sqlite3,sys,json,collections
D=sys.argv[1]; MIN=float(sys.argv[2]) if len(sys.argv)>2 else 8
db=sqlite3.connect(f'file:{D}?mode=ro',uri=True)
# parties: group -> member guids, start/end
parties=collections.defaultdict(set); start={}; end={}
ended=set()
for t,g,p,ty,rid in db.execute("select t,guid,payload,type,run_id from event where subsystem='Group' and feature='run' and type in ('enter','end','leave')"):
    try: d=json.loads(p)
    except: continue
    grp=d.get('group')
    if not grp: continue
    grp=f"run {rid} {grp}"   # group names restart at each boot
    if d.get('what')=='member': parties[grp].add(g)
    if d.get('what')=='start': start.setdefault(grp,t)
    end[grp]=max(end.get(grp,0),t)
    if ty!='enter': ended.add(grp)
names=dict(db.execute("select guid,name from bot"))
COMBAT=('damage.done','heal.done','damage.taken','damage.white')
for grp,mem in parties.items():
    s=start.get(grp); e=end.get(grp)
    # a run still in progress (stopped at a boss) has no end row: its members' last event ends it
    last_t=db.execute(f"select max(t) from event where guid in ({','.join(map(str,mem))})").fetchone()[0]
    if last_t and grp not in ended: e=last_t
    q=f"select t,guid,subsystem,feature,type,x,y,payload from event where guid in ({','.join(map(str,mem))}) and t>=? and t<=? order by t"
    rows=db.execute(q,(s,e)).fetchall()
    act=set(); last={}
    for t,g,ss,f,ty,x,y,p in rows:
        sec=(t-s)//1000
        if ss=='Combat' and f+'.'+ty in COMBAT: act.add(sec)
        if ss=='Travel' and f=='steer': act.add(sec)
        if x is not None:
            if g in last and ((x-last[g][0])**2+(y-last[g][1])**2)>1.0 and t-last[g][2]<3000: act.add(sec)
            last[g]=(x,y,t)
    dur=(e-s)//1000
    gaps=[];cur=None
    for sec in range(dur+1):
        if sec not in act:
            cur=cur or sec
        else:
            if cur is not None and sec-cur>=MIN: gaps.append((cur,sec))
            cur=None
    tot=sum(b-a for a,b in gaps)
    print(f"=== {grp} members {[names.get(m) for m in mem]} run {dur}s, idle windows >= {MIN}s: {len(gaps)}, total {tot}s")
    for a,b in gaps:
        cnt=collections.Counter(); ex={}
        for t,g,ss,f,ty,x,y,p in rows:
            if s+a*1000<=t<s+b*1000 and not (ss=='Debug'):
                k=f"{ss}.{f}.{ty}"; cnt[k]+=1
                if k not in ex: ex[k]=(names.get(g),p[:160])
        top=', '.join(f"{k}x{n}" for k,n in cnt.most_common(6))
        print(f"  {a:5d}-{b:5d}s ({b-a:3d}s): {top}")
        for k in [k for k,_ in cnt.most_common(3)]:
            print(f"        {k} {ex[k][0]}: {ex[k][1]}")
