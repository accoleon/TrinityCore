"""One key's pull rows and Mystic samples over a stretch. usage: tr.py SET INSTANCE FROM_S TO_S"""
import sys, pathlib; sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[2] / 'i1903qz/readers'))
from lib import *
P={'pg':D+'pg.sqlite','qp':D+'qp.sqlite'}
def db(s): return opendb(P.get(s) or SETS.get(s) or s)
def run(s,I,T0,T1):
    d=db(s); rn,=d.execute('select max(run_id) from keystone_run').fetchone()
    k,st,route=d.execute('select id,started_ms,route from keystone_run where run_id=? and instance_id=?',(rn,I)).fetchone()
    m={g:(sp,n,ro) for g,sp,n,ro in d.execute('select guid,spec,name,role from keystone_member where keystone_run=?',(k,))}
    tk=next(g for g in m if m[g][2]=='tank')
    print('##',s,I,route)
    U={u:(e,lo) for u,e,lo in d.execute('select id,entry,low from unit')}
    ms=C.defaultdict(list)
    for tt,g,x,y in d.execute(f"select t,guid,x,y from member_sample where run_id=? and guid in({','.join(map(str,m))}) and t between ? and ? order by t",(rn,st+T0*1000,st+T1*1000)): ms[g].append((tt,x/100,y/100))
    def at(v,tt):
        i=bisect.bisect_right(v,(tt+500,))-1; return v[i] if i>=0 and abs(v[i][0]-tt)<2500 else None
    out=[]
    for tt,u,x,y,hp,mh,sp in d.execute('select t,unit,x,y,hp,max_hp,spell from creature_sample where run_id=? and instance_id=? and t between ? and ? order by t',(rn,I,st+T0*1000,st+T1*1000)):
        if U[u][0]!=245139: continue
        x/=100;y/=100; a={m[g][0]:at(v,tt) for g,v in ms.items()}
        out.append((tt,f"    M{U[u][1]} ({x:.0f},{y:.0f}) {100*hp//max(1,mh)}% cast {sp} tank@{a[m[tk][0]] and tuple(round(z) for z in a[m[tk][0]][1:])} dist { {s_:round(math.hypot(p[1]-x,p[2]-y)) for s_,p in a.items() if p} }"))
    last=-1
    for tt,g,f,ty,pl in d.execute("select t,guid,feature,type,payload from event_row where run_id=? and instance_id=? and t between ? and ? order by t",(rn,I,st+T0*1000,st+T1*1000)):
        j=json.loads(pl)
        if f=='pull' and ty not in('stand_pack','stand_reason','target_damage','melee_gate','move_refused','capacity','route_skip') or ty in('enemy_cast_begin','death') and j.get('caster_entry')==245139:
            for x in('instance_id','party','map','group','run','tank','difficulty','mode','z','map_id','leader','tank_hp_pct','bot'): j.pop(x,None)
            if ty=='enemy_cast_begin': j={x:j[x] for x in('caster_guid','spell','victim_yd') if x in j}
            out.append((tt,f"{m.get(g,('',))[0]} {ty} "+json.dumps(j).replace('"','')))
    step={}
    for tt,s_ in sorted(out):
        if s_.startswith('    M'):
            k_=s_.split()[0]
            if tt-step.get(k_,0)<2000: continue
            step[k_]=tt
        print(round((tt-st)/1000,1),s_[:380])
if __name__=='__main__': run(sys.argv[1],int(sys.argv[2]),float(sys.argv[3]),float(sys.argv[4]))
