"""stretch.py BLOCK [SUFFIX...]: the fights and gaps of one block, one line each: creatures (spawn, route pull, health, seconds alive), gaps by class"""
import budget as B, collections as C, itertools, sys, json
NM={241808:'Matriarch',241809:'Yearling',241813:'Gatherer',241814:'Tender',241816:'Striker',245855:'SPIRIT',245752:'BUSH-STRIKER',241812:'HOARD',241872:'Mauler',241874:'Frostfang',241876:'Revenant',241869:'AVATAR',241911:'Rumbler',250478:'Squall'}
if __name__=='__main__':
    RU=sys.argv.pop(1); d={'7':('run7','5','r7-5'),'8':('run8','6','r8-6')}[RU]; B.DB,B.RUN,B.PK=f'{B.W}/{d[0]}.sqlite',d[1],f'{B.W}/pk/{d[2]}.pkl'
    PS=B.load(); i=int(sys.argv[1]); tot=C.defaultdict(list)
    for P in PS:
        if sys.argv[2:] and P['s'] not in sys.argv[2:]: continue
        a=int(P['B'][i-1]) if i else 0; z=int(P['B'][i]); print(f"\n== {P['s']} +{P['lv']} {B.BL[i]} {a}-{z} ({z-a} s), pulls dead {({k:round(v) for k,v in sorted(P['pd'].items()) if v<=z+1})}")
        sp={}
        for r in B.sqlite3.connect(f'file:{B.DB}?mode=ro',uri=True).execute("select json_extract(payload,'$.guid'),json_extract(payload,'$.spawn_id') from event where run_id=? and feature='pull' and type='engaged' and json_extract(payload,'$.instance_id')=?",(B.RUN,json.loads('0') or P['inst'])): sp[r[0]]=r[1]
        off=C.Counter()
        for k,g in itertools.groupby(range(a,z),key=lambda s:P['cls'][s]):
            g=list(g)
            if k!='fight':
                if len(g)>2: print(f"   {g[0]:5d} {len(g):3d} s {k}")
                continue
            v=[(x0,x1,u,e) for x0,x1,u,e in P['L'] if x0<=g[-1]+1 and x1>=g[0]]; t=[]
            for x0,x1,u,e in sorted(v):
                if e in B.SUM: continue
                rp=B.ROUTE.get(sp.get(u)); t.append(f"{NM.get(e,e)}{'['+str(rp)+']' if rp else '[off '+str(sp.get(u))+']'}{x0-g[0]:.0f}-{x1-g[0]:.0f}")
            nsum=sum(e in B.SUM for _,_,_,e in v); d=sum(P['d'][s] for s in g)/len(g)/1e6
            print(f"   {g[0]:5d} {len(g):3d} s FIGHT {d:.2f}M/s "+' '.join(t)+(f' +{nsum} summons' if nsum else ''))
