"""Energy a second between presses outside and inside Shadow Dance: log (class resources of the casts) and ours (power_before of cast_verified). energy.py DB"""
from aur import *; import json,statistics as S
COST={319175:35,197835:50,280719:30,441776:35,196819:35,426591:25,53:40,185438:45,5938:20,1966:35,185311:20}
def rows_log(route):
    r=ref(route); pl=r.players(); o=[]
    for e in r.events('Casts','Friendlies',0,620):
        if e['type']=='cast' and pl.get(e.get('sourceID'),{}).get('spec')=='Rogue-Subtlety':
            cr=[c for c in e.get('classResources',[]) if c['type']==3]
            if cr: o.append((r.fs(e['timestamp']),e['abilityGameID'],cr[0]['amount'],cr[0].get('cost',0),cr[0]['max']))
    return o
def rows_ours(db,s):
    d=sqlite3.connect(f'file:{db}?mode=ro',uri=True); g=[a for a,m in s.mem.items() if m[0]==261][0]; o=[]
    for t,p in d.execute("select t,payload from event_row where run_id=? and guid=? and feature='rotation' and type in('cast_verified','cast_unverified') and t between ? and ? order by t",(s.run,g,s.st,s.st+620000)):
        p=json.loads(p)
        if 'power_before' in p: o.append(((t-p.get('read_ms',0)-s.st)/1000,p['spell'],p['power_before'],None,100))
    return sorted(o)
if __name__=='__main__':
  for route in ROUTES:
    for lab,s,rows,au in [('log',load_ref(route),rows_log(route),ref_au(route)['Rogue-Subtlety'])]+[(s.name,s,rows_ours(sys.argv[1],s),our_au(sys.argv[1],s)['Rogue-Subtlety']) for s in load_ours(sys.argv[1],route)]:
        N=struck(s); G=C.defaultdict(lambda:[0,0,0]); cap=C.Counter(); num=C.Counter()
        for (t,sp,e,c,m),(t2,sp2,e2,c2,_) in zip(rows,rows[1:]):
            if not .15<t2-t<4: continue
            k=N.get(int(t)); 
            if k is None or k<2: continue
            c=c if c is not None else COST.get(sp,0); sd=up(au.get(185422),t+.05) and up(au.get(185422),t2-.05)
            sdn=not up(au.get(185422),t+.05) and not up(au.get(185422),t2-.05)
            if not(sd or sdn): continue
            G[sd][0]+=e2-e+c; G[sd][1]+=t2-t; num[sd]+=1; cap[sd]+=e2>=98
        print(route,lab,{('dance' if k else 'no dance'):f'{v[0]/max(v[1],.1):.1f}/s over {v[1]:.0f}s, full at {cap[k]/max(num[k],1):.2f}, presses/s {num[k]/max(v[1],.1):.2f}' for k,v in G.items()})
