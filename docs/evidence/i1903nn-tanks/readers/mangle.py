from split import *
import statistics as st, sqlite3
cache=M.WclCache(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"))
b=sys.argv[1]; O=pickle.load(open(b+'.pk','rb')); db=sqlite3.connect(b+'.sqlite')
def sw(H):
    g=[]
    for h in sorted(H,key=lambda h:h[0]):
        if g and h[0]-g[-1][0][0]<.06: g[-1].append(h)
        else: g.append([h])
    return g
for run in("23351536","24953478","23320902"):
    R=refside(run); N=R['names']; r=M.resolve_ref(run,cache); r=r[0] if isinstance(r,tuple) else r
    S=set(R['members'].values())
    def one(lab,o,inc):
        m=next(g for g,s in o['members'].items() if s=="Druid-Guardian"); a=stack0(o['hits'])
        G=sw([h for h in o['hits'] if h[1]==m and nm(h[2],N)=='Mangle' and (lab!='log' or True) and h[0]<(900 if lab=='log' else a+60)])
        for w,f in(('Incarnation',lambda t:any(x<=t<y for x,y in inc)),('without',lambda t:not any(x<=t<y for x,y in inc))):
            P=[g for g in G if f(g[0][0])]; nc=lambda i:[g[i][3]/1e3 for g in P if len(g)>i and not g[i][6]]
            allp=[h[3]/1e3 for g in P for h in g if not h[6]]
            if P: print(run,f"{lab:8}{w:12} swings {len(P):3} targets {st.mean(len(g) for g in P):.1f} nc median {st.median(allp) if allp else 0:5.1f} q10 {sorted(allp)[len(allp)//10]:.1f} q90 {sorted(allp)[9*len(allp)//10]:.1f} by order",[round(st.median(nc(i)),1) if nc(i) else None for i in range(4)])
    m=next(g for g,s in R['members'].items() if s=="Druid-Guardian"); iv=[];on=None
    for e in r.events("Buffs","Friendlies",-7,900):
        if e.get('targetID')==m and e['abilityGameID']==102558:
            t=r.fs(e['timestamp'])
            if e['type']=='applybuff': on=t
            elif e['type']=='removebuff' and on is not None: iv.append((on,t)); on=None
    one('log',R,iv); print('  log incarnation',[round(x) for x,y in iv],'stand',stack0(R['hits']))
    for o in O:
        if set(o['members'].values())!=S: continue
        g=next(g for g,s in o['members'].items() if s=="Druid-Guardian"); iv2=[];on=None
        for t,w in db.execute("select t,what from member_aura where guid=? and spell=102558 order by t",(g,)):
            t=(t-o['start'])/1000
            if w==0: on=t
            elif w==2 and on is not None: iv2.append((on,t)); on=None
        if on: iv2.append((on,999))
        one(o['label'],o,iv2); print('  ',o['label'],[(round(x),round(y)) for x,y in iv2],'stand',stack0(o['hits']))
