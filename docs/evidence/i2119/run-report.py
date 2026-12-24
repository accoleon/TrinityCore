import sqlite3,json,collections,sys
db=sqlite3.connect('file:'+sys.argv[1]+'?mode=ro',uri=True)
names={g:n for g,n in db.execute("select guid,name from bot where name in ('Ellane','Durgan')")}
units={i:(e,n) for i,e,n in db.execute("select id,entry,name from unit")}
low={i:l for i,l in db.execute("select id,low from unit")}
rows=db.execute("select t,guid,subsystem,feature,type,payload,run_id from event_row where guid in (%s) order by id"%','.join(map(str,names))).fetchall()
start={};end={}
for t,g,s,f,ty,p,r in rows:
    d=json.loads(p)
    if s=='Guide' and f=='step' and ty=='open' and d.get('zygor_step')==21: start.setdefault(g,t)
    if ty=='turned_in' and d['quest']==90616: end[g]=t
for g,n in names.items():
    a,b=start[g],end[g]
    W=[(t,s,f,ty,json.loads(p)) for t,gg,s,f,ty,p,r in rows if gg==g and a<=t<=b]
    print(f"== {n} guid {g}: step 21 open -> turned in {round((b-a)/1000,1)} s; open t={a} turnin t={b}")
    c=collections.Counter(f"{f}/{ty}" for t,s,f,ty,d in W if any(k in ty for k in('skip','timeout','failed','gm','evade','problem','hold','died','revived')) or 'evade' in f)
    print(' events',dict(c))
    fin={}
    for t,s,f,ty,d in W:
        if f=='quest' and ty=='objective': fin[d['objective']]=(d['to'],d['required'],d['object'])
    print(' objectives',fin)
    deaths=collections.Counter(d.get('killer_name') for t,s,f,ty,d in W if ty=='died'); print(' deaths',dict(deaths),'graveyard',sum(1 for *_,d in W if d.get('how')=='graveyard'),'dead_ms',sum(d.get('dead_ms',0) for t,s,f,ty,d in W if ty=='revived'))
    print(' hold ms max by kind',[(d['kind'],d['held_ms'],d['interact_charged_ms']) for t,s,f,ty,d in W if ty=='hold'])
print('-- kills by entry: at each objective credit, the last creature of that objective the bot damaged')
kinds={463673:{243771,243772,243773,243774},463676:{243780},463647:{243779},463671:{243776},463672:{248986},463677:{243778}}
for g,n in names.items():
    k=collections.Counter(); last={}
    dmg=db.execute("select t,target from damage_done where guid=? and t>=? and t<=? order by t",(g,start[g],end[g])).fetchall()
    for t,gg,s,f,ty,p,r in rows:
        if gg!=g or f!='quest' or ty!='objective' or not (start[g]<=t<=end[g]): continue
        d=json.loads(p); oid=d['objective']
        if oid not in kinds: continue
        cand=[units[x][0] for tt,x in dmg if tt<=t and x in units and units[x][0] in kinds[oid]]
        k[cand[-1] if cand else 0]+=d['to']-d['from']
    print(n,dict(sorted(k.items())))
