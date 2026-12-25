# per key and its own log: the stretch from The Hoardmonger's death to the ridge Avatar's death, by place.
# usage: parts.py DB RUN [events.pkl]
import sqlite3,sys,json,pickle,tomllib,re,statistics as S,collections as C
W='/home/accoleon/wowmidnight/'
T=tomllib.load(open(W+'tools/mplus-run/dungeons/den-of-nalorakk.toml','rb'))
PL={p['name']:p for p in T['place']}
GD=open(W+'dungeon_guides/den-of-nalorakk.guide').read()
PULLS=C.defaultdict(dict)
for m in re.finditer(r'^route keystone(?:/(\S+))? (\d+) spawn (\S+)',GD,re.M):
    PULLS[m[1] or 'blood'][int(m[2])]=[int(x) for x in m[3].split(',')]
OWN={'blood':26968381}
def logrun(route): return OWN.get(route) or int(route.split('-')[1])
def gaps(ts,a,b,lim=3.0):
    x=sorted([a]+[t for t in ts if a<=t<=b]+[b]); g=[(p,q) for p,q in zip(x,x[1:]) if q-p>lim]
    return g
def log(route,refs):
    r=refs[logrun(route)]; rid=str(r['run'])
    s={n:PL[n]['log_fight_s'][rid] for n in ('valley','snow field','ridge')}
    bd=[b for b in r['bosses'] if b[0]==241812][0][2]; se=[b for b in r['bosses'] if b[0]==244100][0][1]
    av=[(d[0],k) for d in [(x[0],x[1],x[2]) for x in r['edeaths']] for k in [(d[1],d[2])] if r['U'].get(k,{}).get('entry')==241869 and s['ridge']<d[0]<se+90]
    if not av: 
        a=max((u['ev'][-1][0],k) for k,u in r['U'].items() if u['entry']==241869 and u['ev'] and u['ev'][0][0]<se); av=[a]
    end=av[-1][0]
    ev=sorted((e[0],e[1],u['entry'],k) for k,u in r['U'].items() for e in u['ev'] if bd<=e[0]<=end)
    return dict(b=[bd,s['valley'],s['snow field'],s['ridge'],end],ev=ev,dead=[d[0] for d in r['deaths'] if bd<d[0]<=end])
def ours(d,run,inst,route,st):
    f=lambda t:(t-st)/1000
    q=d.execute("select max(c.end_ms) from creature_combat c join unit u on u.id=c.unit where run_id=? and instance_id=? and entry=241812 and killer is not null",(run,inst)).fetchone()[0]
    if not q:
        # staged past the boss: the stretch begins as the key's clock runs, unless he stands and fights
        if d.execute("select 1 from creature_combat c join unit u on u.id=c.unit where run_id=? and instance_id=? and entry=241812",(run,inst)).fetchone(): return None
        q=st
    eng={}
    for t,p in d.execute("select t,payload from event_row where run_id=? and instance_id=? and feature='pull' and type='engaged' order by t",(run,inst)):
        j=json.loads(p); eng.setdefault(j['spawn_id'],(t,j['guid'],j['entry']))
    def first(n):
        sp={s for i in PL[n]['pulls'][route] for s in PULLS[route][i]}
        x=[eng[s][0] for s in sp if s in eng and eng[s][0]>q-20000]; return f(min(x)) if x else None
    b=[f(q)]+[first(n) for n in ('valley','snow field','ridge')]
    e=None
    if 12195086 in eng:
        z=d.execute("select max(c.end_ms) from creature_combat c join unit u on u.id=c.unit where run_id=? and instance_id=? and u.guid=? and end_hp<=0",(run,inst,eng[12195086][1])).fetchone()[0]
        if z: e=f(z)
    now=f(d.execute("select max(t) from damage_done where run_id=? and instance_id=?",(run,inst)).fetchone()[0] or st)
    # a place reached only after the Avatar's death is past the measured window
    if e: b=[b[0]]+[v if v is not None and v<e else None for v in b[1:]]
    b.append(e)
    end=e or now
    ev=[(f(t),a or 0,en,u) for t,a,en,u in d.execute("select d.t,d.amount,u.entry,d.target from damage_done d join unit u on u.id=d.target where d.run_id=? and d.instance_id=? and d.t between ? and ? and u.guid like 'Creature%' order by d.t",(run,inst,q,st+end*1000))]
    dead=[f(t) for t, in d.execute("select t from damage_taken where run_id=? and instance_id=? and killed=1 and t between ? and ? order by t",(run,inst,q,st+end*1000))]
    return dict(b=b,ev=ev,dead=dead,now=now)
N=['walk','valley','snow field','ridge to Avatar dead']
def rows(x):
    b=x['b']; o=[]
    for i,n in enumerate(N):
        a=b[i]; z=b[i+1]
        if a is None: o.append(None); continue
        cut=z is None
        if cut: z=next((v for v in b[i+2:] if v),None) or x.get('now')
        e=[v for v in x['ev'] if a<=v[0]<z]; g=gaps([v[0] for v in e],a,z)
        kinds={v[3] for v in e if v[2] not in(246591,)}
        o.append(dict(a=a,z=z,sec=z-a,idle=sum(q-p for p,q in g),gaps=g,dmg=sum(v[1] for v in e)/1e6,n=len(kinds),dead=sum(a<=t<z for t in x['dead']),cut=cut))
    return o
if __name__=='__main__':
    refs={r['run']:r for r in pickle.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903nm-spirit/work/refs.pkl','rb'))}
    d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=int(sys.argv[2])
    last=None
    for inst,route,st in d.execute("select instance_id,route,started_ms from keystone_run where run_id=? order by route,instance_id",(run,)).fetchall():
        L=lambda n,r:' | '.join('-' if v is None else f"{v['sec']:.0f}{'+' if v['cut'] else ''}s idle {v['idle']:.0f} {v['dmg']:.0f}M {v['dmg']/max(1,v['sec']-v['idle']):.2f}M/s n{v['n']} d{v['dead']}" for v in r)
        if route!=last: r=rows(log(route,refs)); print(f"\n{route} LOG {logrun(route)}: {L(0,r)}"); [print('     gaps',N[i],[(round(p-v['a']),round(q-p)) for p,q in v['gaps']]) for i,v in enumerate(r)]
        last=route
        x=ours(d,run,inst,route,st)
        if not x: print(route,inst,'boss alive'); continue
        r=rows(x); print(f" key {inst} (boss dead {x['b'][0]:.0f}): {L(0,r)}")
        for i,v in enumerate(r):
            if v: print('     gaps',N[i],round(v['a']),[(round(p-v['a']),round(q-p)) for p,q in v['gaps']])
