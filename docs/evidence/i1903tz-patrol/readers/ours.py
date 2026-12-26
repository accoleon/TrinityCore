"""ours.py DB...: every entry of a creature into a fight in the archives, with its cause. Prints JSON lines."""
import sqlite3,sys,json,bisect,statistics
from geo import *
AGGRO=20.0      # a member this near may have been noticed (15 yd, both reaches, a level's yards)
def nearest_spawn(entry,x,y,z):
    best=None
    for g,s in S.items():
        if s['entry']!=entry: continue
        p=patrol(g); d=min(math.dist((x,y,z),(s['x'],s['y'],s['z'])), segdist((x,y,z),p) if p else 1e9)
        if best is None or d<best[0]: best=(d,g)
    return best
def read(db):
    c=sqlite3.connect(f'file:{db}?mode=ro',uri=True); tag=os.path.basename(db)[:-7]
    U={i:(low,e,n) for i,low,e,n in c.execute('select id,low,entry,name from unit')}
    UN={i:(n,g.split('-')[0],e) for i,g,e,n in c.execute('select id,guid,entry,name from unit')}
    for k,run,inst,st,end,level,route in c.execute('select id,run_id,instance_id,started_ms,ended_ms,level,route from keystone_run').fetchall():
        M={g:(n,sp) for g,n,sp in c.execute('select guid,name,spec from keystone_member where keystone_run=?',(k,))}
        gs=','.join(map(str,M)); end=end or st+2700000
        rows=c.execute('select unit,begin_ms,begin_x,begin_y,begin_z,end_ms,end_by,boss from creature_combat where run_id=? and instance_id=? and begin_ms>=? order by begin_ms',(run,inst,st-20000)).fetchall()
        done=collections.defaultdict(list)
        for u,t,g,sp in c.execute(f'select target,t,guid,spell from damage_done where run_id=? and guid in ({gs}) and t between ? and ? order by t',(run,st-20000,end)): done[u].append((t,g,sp))
        taken=collections.defaultdict(list)
        for u,t,g,sp in c.execute(f'select source,t,guid,spell from damage_taken where run_id=? and guid in ({gs}) and source is not null and t between ? and ? order by t',(run,st-20000,end)): taken[u].append((t,g,sp))
        pos=collections.defaultdict(list); tgt=collections.defaultdict(list)
        for u,t,x,y,z,tg in c.execute('select unit,t,x,y,z,target from creature_sample where run_id=? and instance_id=? order by t',(run,inst)): (pos[u].append((t,x/100,y/100,z/100)), tgt[u].append((t,tg)))
        mp=collections.defaultdict(list)
        for g,t,x,y,z,f in c.execute(f'select guid,t,x,y,z,flags from member_sample where run_id=? and instance_id=? and guid in ({gs}) order by t',(run,inst)): mp[g].append((t,x/100,y/100,z/100,f))
        def at(L,t,tol=700):
            i=bisect.bisect_left(L,(t,)); b=None
            for j in (i-1,i):
                if 0<=j<len(L) and abs(L[j][0]-t)<=tol and (b is None or abs(L[j][0]-t)<abs(b[0]-t)): b=L[j]
            return b
        E=[]
        for u,b,x,y,z,e,by,boss in rows:
            if u not in U: continue
            ns=nearest_spawn(U[u][1],x,y,z)
            E.append(dict(u=u,b=b,p=(x,y,z),e=e or end,by=by,spawn=ns[1] if ns and ns[0]<=25 else None,off=ns and round(ns[0],1),name=U[u][2],entry=U[u][1]))
        for r in E:
            if not r['spawn'] or S[r['spawn']]['faction'] not in (16,2136): continue
            b=r['b']; g=r['spawn']
            mates=[o for o in E if o['spawn'] and o is not r and pack(o['spawn'])==pack(g) and 0<=b-o['b']<=150]
            blow=[h for h in done[r['u']] if b-1000<=h[0]<=b+60]
            near=sorted((round(math.dist(m[1:4],r['p']),1),M[q][1]) for q in mp for m in [at(mp[q],b)] if m and m[4]&1)
            callers=[]
            for o in E:
                if o is r or not o['spawn'] or pack(o['spawn'])==pack(g) or S[o['spawn']]['faction']!=S[g]['faction']: continue
                dt=b-o['b']
                if o['b']<=b-1400 and o['e']>b-1600:
                    fresh=1400<=dt<=1800; p=o['p'] if fresh else None
                    d=math.dist(p,r['p']) if fresh else 1e9
                    q=at(pos[o['u']],b-1500)
                    d2=math.dist(q[1:4],r['p']) if q else 1e9
                    if min(d,d2)<=12: callers.append((not fresh,round(min(d,d2),1),o['spawn'],o['name'],dt))
            callers.sort()
            fb=next((h for h in done[r['u']] if h[0]>=b-1000),None); ft=next((h for h in taken[r['u']] if h[0]>=b-100),None)
            ft1=next(((t-b,UN.get(tg)) for t,tg in tgt[r['u']] if b-50<=t<=b+4000 and tg),None)
            yield dict(set=tag,key=k,inst=inst,run=run,route=route,level=level,s=round((b-st)/1000,2),spawn=g,name=r['name'],pack=pack(g),off=r['off'],mates=[o['spawn'] for o in mates],
                blow=[(h[0]-b,M[h[1]][1],h[2]) for h in blow][:3],near=near[:2],callers=callers[:3],target=ft1,next_blow=fb and (fb[0]-b,M[fb[1]][1],fb[2]),next_hit=ft and (ft[0]-b,M[ft[1]][1],ft[2]),b=b,by=r['by'],p=[round(v,1) for v in r['p']],
                engaged=sum(1 for o in E if o['b']<b-200 and o['e']>b))
if __name__=='__main__':
    for db in sys.argv[1:]:
        for r in read(db): print(json.dumps(r))
