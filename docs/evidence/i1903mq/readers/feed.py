"""feed.py DB:RUN ... > feed.tsv: the recorded state of every fight with a Spirit of Hunger, a line each half second as the plan runs, for replay.cpp.
F party                                       a new fight
T ms fighting area_per_sec                    a plan
E guid entry health                           a living Spirit of Hunger or Starvation Effigy; an effigy: + cast_left_ms (-1: none)
D bot spec rate                               a damage dealer
H bot guid damage                             what the dealer has dealt to it so far"""
import sys,sqlite3,json,collections as C,bisect
sys.path.insert(0,__import__('os').path.join(__import__('os').path.dirname(__import__('os').path.abspath(__file__)),'../../i1903mp/readers')); from orders import load
SPIRIT,EFF=245855,245567
for a in sys.argv[1:]:
    path,runs=a.split(':'); db=sqlite3.connect(f'file:{path}?immutable=1',uri=True); n,O=load(a)
    spec=dict(db.execute('select guid,max(spec) from encounter_player where spec>0 group by 1'))
    party=C.defaultdict(set); inst={}
    for o in O: party[o['run'],o['party']].add(o['bot'])
    bp=C.defaultdict(list)
    for o in O: bp[o['run'],o['bot']].append((o['t0'],o['party']))
    for v in bp.values(): v.sort()
    def pof(r,g,t):
        v=bp.get((r,g)); 
        if not v: return None
        i=bisect.bisect_right(v,(t,1e9))-1; return v[max(i,0)][1]
    dm=C.defaultdict(list)
    for r,t,g,p in db.execute(f"select run_id,t,guid,payload from event where run_id in ({runs}) and map=2825 and subsystem='Combat' and feature='damage' and type='done' order by t"):
        q=json.loads(p); pt=pof(r,g,t)
        if pt and q['target_entry']: dm[r,pt].append((t,g,int(q['target_guid'].split('-')[-1],16),q['target_entry'],q['amount'],q['killed']))
    casts=C.defaultdict(list)
    for r,t,p in db.execute(f"select run_id,t,payload from event where run_id in ({runs}) and type='enemy_cast_begin' and payload like '%\"caster_entry\":245567%'"):
        q=json.loads(p); casts[r,q['caster_guid']].append(t)
    role=C.defaultdict(C.Counter)
    for k,ev in dm.items():
        by=C.defaultdict(list)
        for e in ev: by[e[2]].append(e)
        full={g:sum(x[4] for x in v) for g,v in by.items()}; top=max([full[g] for g,v in by.items() if v[0][3]==EFF and any(x[5] for x in v)] or [2.4e6])
        dealers=[b for b in party[k] if spec.get(b) in(71,261,262,260,103)]
        if len(dealers)<2: continue
        for g,v in by.items():
            if v[0][3]!=SPIRIT or full[g]<5e6: continue
            lo,hi=v[0][0],v[-1][0]
            ef=[x for x,w in by.items() if w[0][3]==EFF and lo-3000<=w[0][0]<=hi]
            if not ef: continue
            print('F',f'{n}/{k[0]}/{k[1]}/{g}')
            win=[e for e in ev if lo-1000<=e[0]<=hi+1000]; ts=[e[0] for e in win]
            for t in range(lo,hi+1,500):
                i=bisect.bisect_right(ts,t); recent=[e for e in win[bisect.bisect_left(ts,t-4000):i] if e[3] not in(SPIRIT,EFF)]
                loss=C.Counter()
                for e in recent: loss[e[2]]+=e[4]/4
                fight=len({e[2] for e in win[bisect.bisect_left(ts,t-8000):i]}-{e[2] for e in win[:i] if e[5]})
                l=sorted(loss.values()); print('T',t-lo,max(fight,1),int(l[len(l)//2]) if l else 0)
                print('E',g,SPIRIT,int(full[g]-sum(x[4] for x in v if x[0]<=t))+1,-1)
                for x in ef:
                    w=by[x]; cs=casts.get((k[0],x),[]); born=(cs[0]-2000 if cs else w[0][0])
                    if born<=t<w[-1][0] or (born<=t and not any(y[5] for y in w) and t<w[-1][0]):
                        c=[y for y in cs if y<=t<y+6000]; hp=max(full[x],top*0.6) if not any(y[5] for y in w) else full[x]
                        print('E',x,EFF,int(hp-sum(y[4] for y in w if y[0]<=t))+1,c[0]+6000-t if c else -1)
                for b in dealers:
                    d=sum(e[4] for e in win[:i] if e[1]==b); print('D',b,spec[b],int(d*1000/max(t-lo+1000,3000)))
                for b in dealers:
                    for x in ef:
                        s=sum(y[4] for y in by[x] if y[0]<=t and y[1]==b)
                        if s: print('H',b,x,s)
