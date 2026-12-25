# the ridge gather: each damage dealer's planned big spells (60 s recovery or more by the plan): fired at which second of the gather, or when it was last fired before it; the log's beside. usage: ridgecd.py DB RUN
import sys,sqlite3,json,pickle,re,collections as C
from parts import *
refs={r['run']:r for r in pickle.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903nm-spirit/work/refs.pkl','rb'))}; K=pickle.load(open('casts.pkl','rb'))
BIG={1719:'Recklessness',107574:'Avatar',227847:'Bladestorm',446035:'Bladestorm',121471:'Shadow Blades',185313:'Shadow Dance',280719:'Secret Technique',365350:'Arcane Surge',321507:'Touch of the Magi',114050:'Ascendance',114051:'Ascendance',191634:'Stormkeeper',265187:'Demonic Tyrant',384352:'Doom Winds',167105:'Colossus Smash',2825:'Bloodlust',32182:'Heroism',80353:'Time Warp'}
d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=int(sys.argv[2]); last=None; tot=C.Counter()
for inst,route,st in d.execute("select instance_id,route,started_ms from keystone_run where run_id=? order by route,instance_id",(run,)).fetchall():
    x=ours(d,run,inst,route,st); L=log(route,refs); k=K[logrun(route)]
    if route!=last:
        last=route; a=L['b'][3]; o=C.defaultdict(list)
        for t,src,sp,ty,*_ in k['casts']:
            if sp in BIG and ty=='cast' and a-75<=t<a+70: o[BIG[sp]].append(round(t-a))
        print('##',route,'LOG',dict(o)); want={n for n,v in o.items() if any(-5<=q<=40 for q in v)}
    if not x or x['b'][3] is None: continue
    a=st+x['b'][3]*1000; o=C.defaultdict(list)
    for t,p in d.execute("select t,json_extract(payload,'$.spell') from event_row where run_id=? and instance_id=? and feature='rotation' and type='cast_verified' and t between ? and ?",(run,inst,a-75000,a+70000)):
        if p in BIG: o[BIG[p]].append(round((t-a)/1000))
    for n in want: tot[n,'pressed in -5..40 s' if any(-5<=q<=40 for q in o.get(n,[])) else 'spent -75..-5 s' if any(q<-5 for q in o.get(n,[])) else 'later or never']+=1
    print('  ',inst,dict(o))
for k,v in sorted(tot.items()): print(v,k)
