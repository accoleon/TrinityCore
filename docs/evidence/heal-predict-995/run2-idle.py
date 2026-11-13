import re,sys,sqlite3,datetime
db,logdir=sys.argv[1],sys.argv[2]; guid=13; since=sys.argv[3]
files=sys.argv[4:]
con=sqlite3.connect('file:%s?mode=ro'%db,uri=True)
rows=con.execute("select t,type,payload from event where guid=? and feature='rotation' and type in ('engage','fight_end') and t>=? order by t",(guid,int(since))).fetchall()
# windows engage->fight_end
wins=[];cur=None
for t,ty,p in rows:
    if ty=='engage' and cur is None: cur=t
    elif ty=='fight_end' and cur is not None:
        wins.append((cur,t)); cur=None
# merge windows closer than 1500ms
merged=[]
for w in wins:
    if merged and w[0]-merged[-1][1]<1500: merged[-1]=(merged[-1][0],w[1])
    else: merged.append(w)
casts=[]
rx=re.compile(r"^(\d{4}-\d\d-\d\d_\d\d:\d\d:\d\d) INFO Bot 'Korban' \[native\] rotation cast spell (\d+) on '(\w+)'")
for f in files:
    for l in open(f,errors='replace'):
        m=rx.match(l)
        if m:
            t=datetime.datetime.strptime(m.group(1),"%Y-%m-%d_%H:%M:%S").replace(tzinfo=datetime.timezone.utc).timestamp()*1000
            casts.append((t,int(m.group(2))))
tot=0;n=0;longest=0
for a,b in merged:
    secs=(b-a)/1000
    cs=sorted(t for t,s in casts if a-1000<=t<=b+1000)
    gaps=[ (y-x)/1000 for x,y in zip(cs,cs[1:])]
    first=(cs[0]-a)/1000 if cs else secs
    lg=max(gaps+[first]) if cs else secs
    print("window %.1fs  casts %d  gcd slots %.1f  first cast after %.1fs longest gap %.1fs"%(secs,len(cs),secs/1.5,first,lg))
    tot+=secs;n+=len(cs);longest=max(longest,lg)
print("TOTAL in-combat %.1fs, casts %d, slots(1.5s) %.1f, share %.0f%%, longest gap %.1fs"%(tot,n,tot/1.5,100*n/max(tot/1.5,1e-9),longest))
