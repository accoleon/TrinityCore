"""cdtimes.py DB:RUN PKL: when each dealer pressed its long cooldowns in the whole stage, seconds before/after Nanea's first hit"""
import sqlite3,json,pickle,sys,collections
db,run=sys.argv[1].split(':'); O=pickle.load(open(sys.argv[2],'rb'))
d=sqlite3.connect(f'file:{db}?mode=ro',uri=True); g=dict(d.execute("select guid,name from bot"))
W={1277933:'Prep',102543:'Incarn',107574:'Avatar',13750:'AR',1236616:'Potion'}
first=dict(d.execute("select guid,min(t) from event where run_id=? group by guid",(run,)))
for guid,n in sorted(g.items(),key=lambda x:x[1][-2:]):
    if n[:4] not in('Saed','Tufl','Tret') or n[4:] not in O: continue
    v=O[n[4:]]; x=collections.defaultdict(list); t0=None
    for t,p in d.execute("select t,payload from event where run_id=? and guid=? and type='cast_verified' and feature='rotation'",(run,guid)):
        p=json.loads(p)
        if p['spell'] in W: x[W[p['spell']]].append(t)
    # align with the party's cut: a = seconds after P['T']; the pickled rows give a cast at a known offset
    ref=[(r[0],r[4]['spell']) for r in v['rows'] if r[1]==n[:4] and r[3]=='cast_verified']
    allc=[(t,json.loads(p)['spell']) for t,p in d.execute("select t,payload from event where run_id=? and guid=? and type='cast_verified' and feature='rotation'",(run,guid))]
    from itertools import islice
    k=[s for _,s in ref[:12]]; S=[s for _,s in allc]
    i=next((i for i in range(len(S)) if S[i:i+12]==k),None)
    if i is None: print(n,'no align'); continue
    z=allc[i][0]-ref[0][0]*1000
    print(n,'stage start',round((allc[0][0]-z)/1000),{k:[round((t-z)/1000) for t in v] for k,v in x.items()})
