import sys,sqlite3,json,collections as C
from lib import *
db,run,aura,lim=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]),float(sys.argv[4])
L=ours(db,run); c=sqlite3.connect(f"file:{db}?mode=ro",uri=True); names=dict(c.execute("select guid,name from bot")); g={n:i for i,n in names.items()}
disp=[(t,json.loads(p)) for t,p in c.execute("select t,payload from event where run_id=? and feature='dispel' and type='cast' order by t",(run,))]
od=[(t,json.loads(p)) for t,p in c.execute("select t,payload from event where run_id=? and feature='controller' and type='order' and payload like '%\"kind\":\"dispel\"%' order by t,id",(run,))]
stun=[]
for a in L:
    if a["aura"]!=aura or a["level"] is None and 0: continue
    if a.get("age",99)<lim: continue
    s=a["party"]; t0=a["t0"]; t1=a["t1"] or t0+20000
    print(f"## {a['run']} {s} +{a['level']} on {a['bearer']} t0 {t0} age {a.get('age')} {a['why']} by {a['by']} ticks {a['ticks']}")
    for t,d in disp:
        if d["dispeller"].endswith(s) and t0-8500<=t<=t1+100: print(f"   {(t-t0)/1e3:6.2f} cast {d['dispeller'][:-2]} {d['spell']} -> {d['target'][:-2]} {d['aura']} {d['result']} since {d['since_applied_ms']}")
    for t,d in od:
        if t0-100<=t<=t1+100 and d.get("target","").endswith(s): print(f"   {(t-t0)/1e3:6.2f} order {d.get('id',d.get('order_id'))} {d.get('state')} {d.get('reason')} {d.get('bot','')[:-2]} {d.get('spell')} -> {d['target'][:-2]} {d['aura']} cand {d.get('candidates')}")
    H=g.get("Kukokarn"+s) or g.get("Braev"+s)
    for t,f,ty,p in c.execute("select t,feature,type,payload from event where run_id=? and guid=? and t between ? and ? and ((feature='heal' and type='cast') or (feature='cooldown' and type='cast') or (feature='rotation' and type in('cast_refused','resurrect','interrupt'))) order by t",(run,H,t0-1500,t1+100)):
        d=json.loads(p)
        if f=="rotation" and ty=="cast_refused" and "77130" not in str(d["spell"]): continue
        print(f"   {(t-t0)/1e3:6.2f} healer {f} {ty} {d.get('spell')} {d.get('target','')[:-2]} {d.get('now_pct','')} {d.get('result','')} line {d.get('line')}")
    for t,ty,p in c.execute("select t,type,payload from event where run_id=? and guid=? and t between ? and ? and ((feature='metrics' and type='aura') or feature='death') order by t",(run,g.get("Kukokarn"+s) or g.get("Braev"+s),t0-1500,t1+100)):
        d=json.loads(p)
        if ty=="aura" and '"self":true' not in p and d.get("caster") not in g: print(f"   {(t-t0)/1e3:6.2f} healer aura {d.get('what')} {d.get('spell')} {d.get('caster')}")
        elif ty!="aura": print(f"   {(t-t0)/1e3:6.2f} healer death {ty} {p[:120]}")
