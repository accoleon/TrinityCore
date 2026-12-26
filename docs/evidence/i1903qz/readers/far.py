import sys; sys.path.insert(0,'.')
from lib import *
import pickle
r=pickle.load(open('/tmp/ourstops.pkl','rb'))
for S_,I,T0 in (('pu',3,1475.3),('qm',5,1474.6),('qm',2,1560.0),('pu',7,1401.7),('qf',4,1419.4)):
    x=next(x for x in r if (x['set'],x['inst'],x['t'],x['spell'])==(S_,I,T0,1297778)); d=opendb(SETS[S_]); rn=d.execute('select max(run_id) from keystone_run').fetchone()[0]
    G={g:(sp,n) for g,sp,ro,n in next(m for d_,rn_,i_,st,en,m in keys(S_,x['route'],None) if 0) } if 0 else None
    k,st=d.execute('select id,started_ms from keystone_run where run_id=? and instance_id=?',(rn,I)).fetchone()
    m={g:sp for g,sp in d.execute('select guid,spec from keystone_member where keystone_run=?',(k,))}; tk=next(g for g,s in m.items() if s in(250,268,104))
    t=x['tms']; print('\n##',S_,I,T0)
    U={u:(e,lo) for u,e,lo in d.execute('select id,entry,low from unit')}
    cs=C.defaultdict(list)
    for tt,u,xx,yy,hp,mh,sp in d.execute('select t,unit,x,y,hp,max_hp,spell from creature_sample where run_id=? and instance_id=? and t between ? and ? order by t',(rn,I,t-16000,t+6000)): cs[u].append((tt,xx/100,yy/100,hp,mh,sp))
    comb=d.execute('select unit,begin_ms,end_ms,end_by from creature_combat where run_id=? and instance_id=? and begin_ms<? and (end_ms>? or end_ms is null)',(rn,I,t,t-1000)).fetchall()
    print(' in fight',[(U[u][0],U[u][1],round((b-st)/1000),round(((e or 0)-st)/1000)) for u,b,e,_ in comb])
    ms=C.defaultdict(list)
    for tt,g,xx,yy in d.execute(f"select t,guid,x,y from member_sample where run_id=? and guid in({','.join(map(str,m))}) and t between ? and ? order by t",(rn,t-16000,t+6000)): ms[g].append((tt,xx/100,yy/100))
    def at(v,tt):
        i=bisect.bisect_right(v,(tt+400,))-1; return v[i] if i>=0 and abs(v[i][0]-tt)<2500 else None
    me=next(u for u,(e,lo) in U.items() if lo==x['guid'] and e==x['entry'] and u in cs)
    for o in range(-14,6,2):
        c=at(cs[me],t+o*1000); q=[at(ms[g],t+o*1000) for g in m]; a=at(ms[tk],t+o*1000)
        near=[(U[u][0],round(math.hypot(z[1]-a[1],z[2]-a[2])),round(100*z[3]/z[4])) for u,v in cs.items() for z in[at(v,t+o*1000)] if z and a and z[3]>0 and u!=me and any(u==b[0] for b in comb)]
        print(o,'mystic',c and (round(c[1]),round(c[2]),f'{100*c[3]//c[4]}%',c[5]),'| tank',a and (round(a[1]),round(a[2])),'| dist',{m[g]:c and p and round(math.hypot(p[1]-c[1],p[2]-c[2])) for g,p in zip(m,q)},'| others',near[:6])
    for tt,g,ty,pl in d.execute("select t,guid,type,payload from event_row where run_id=? and instance_id=? and feature in('controller','dungeon','pull','gather','chain') and type not in('order') and t between ? and ? order by t limit 400",(rn,I,t-14000,t+4000)):
        if ty in('chain_begin','stand','leave_open','pull_begin','gather','walk_on','pull_plan','pull','tank_leaves','leftover','chain','rest','carry','carry_on','begin','next_pull'): print('  ',round((tt-t)/1000,1),ty,pl[:260])
    print(C.Counter(ty for ty, in d.execute("select type from event_row where run_id=? and instance_id=? and t between ? and ? and type!='order'",(rn,I,t-14000,t+4000))).most_common(28))
