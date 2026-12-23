import sys,sqlite3,json,collections as C,statistics as S
sys.path.insert(0,__import__('os').path.join(__import__('os').path.dirname(__import__('os').path.abspath(__file__)),'../../i1903mp/readers')); from orders import load
for a in sys.argv[1:]:
    path,runs=a.split(':'); db=sqlite3.connect(f'file:{path}?immutable=1',uri=True); n,O=load(a)
    die={}
    for r,t,p in db.execute(f"select run_id,t,payload from event where run_id in ({runs}) and map=2825 and feature='pull' and type='kill'"):
        q=json.loads(p); die[r,int(q['group'].split('-')[-1],16),int(q['guid'].split('-')[-1],16)]=t
    gc=C.defaultdict(list)
    for r,t,p in db.execute(f"select run_id,t,payload from event where run_id in ({runs}) and feature='controller' and type='guard_caster'"):
        q=json.loads(p); gc[r,q['caster_guid']].append((t,q['state'],q['nearest_yd'],q['stand_yd']))
    pr=C.defaultdict(list)
    for r,t,p in db.execute(f"select run_id,t,payload from event where run_id in ({runs}) and feature='controller' and type='priority_enemy'"):
        q=json.loads(p); pr[r,q['party']].append((t,q['guid'],q['entry']))
    seq=C.defaultdict(list)
    for o in O: seq[o['run'],o['party'],o['bot']].append(o)
    c=C.Counter(); d=C.defaultdict(list)
    for k,v in seq.items():
        v.sort(key=lambda o:o['t0'])
        for i,o in enumerate(v):
            if o['role'] not in('guard','escort') or not o['end']: continue
            dt=die.get((o['run'],o['party'],o['guid']),9e18); e=o['end']; nx=v[i+1] if i+1<len(v) and v[i+1]['t0']-e<=100 else None
            pp=[x for x in pr[o['run'],o['party']] if x[0]<=e+100]; pnow=pp[-1] if pp else None
            why='died' if dt<=e+800 else 'became the priority enemy' if pnow and pnow[1]==o['guid'] and abs(pnow[0]-e)<700 else 'party priority chosen within 0.7 s' if pnow and abs(pnow[0]-e)<700 else ''
            to='-' if not nx else ('same ' if nx['guid']==o['guid'] else {245855:'Spirit ',245567:'Effigy ',241814:'Tender '}.get(nx['entry'],'other '))+nx['role']
            c[o['role'],o['reason'],why,to]+=1; d[o['role'],o['reason'],why,to].append((e-o['t0'])/1000)
    print(n)
    for k,x in c.most_common(28): print('  ',x,*k,'| held %.1f'%S.median(d[k]))
