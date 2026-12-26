"""Every interruptible cast of our keys: begun, how it ended, each member's distance and what the kick orders did.
usage: ourstops.py OUT.pkl NAME[=PATH] ..."""
from lib import *
import pickle
SPELLS={1297778,1241214,1246687,1309919,1235829,1297696,1290205}
rows=[]
for arg in sys.argv[2:]:
    s,_,p=arg.partition('='); d=opendb(p or SETS[s])
    rn=d.execute('select max(run_id) from keystone_run').fetchone()[0]
    for k,i,st,en,route,party in d.execute('select id,instance_id,started_ms,ended_ms,route,party from keystone_run where run_id=?',(rn,)).fetchall():
        m=d.execute('select guid,spec,role,name from keystone_member where keystone_run=?',(k,)).fetchall(); nm={n:(g,sp,ro) for g,sp,ro,n in m}; G={g:(sp,ro,n) for g,sp,ro,n in m}
        ev=[(t,g,ty,json.loads(pl)) for t,g,ty,pl in d.execute("select t,guid,type,payload from event_row where run_id=? and instance_id=? and t>=? and type in('enemy_cast_begin','enemy_cast','interrupt_outcome','kick_unassigned','kick_refused','kick_blocked','kick_step_refused','kick_step_in','stop_order','stop_cast','stop_dropped','stop_walk','kick_left_to_reflect','order','kick_skip') order by t",(rn,i,st))]
        gu=','.join(str(x) for x in G)
        for t,g,ty,pl in d.execute(f"select t,guid,type,payload from event_row where run_id=? and instance_id is null and t>=? and type in('enemy_cast_begin','enemy_cast','kick_unassigned','kick_left_to_reflect','stop_order','stop_cast','stop_dropped','interrupt_outcome','kick_refused','kick_blocked','kick_step_refused','kick_step_in','stop_walk')",(rn,st)):
            j=json.loads(pl)
            if j.get('instance_id')==i or (j.get('instance_id') is None and g in G): ev.append((t,g,ty,j))
        ev.sort(key=lambda x:x[0]); T=[e[0] for e in ev]
        ms=C.defaultdict(list)
        for t,g,x,y,z,hp,mh in d.execute(f'select t,guid,x,y,z,hp,max_hp from member_sample where run_id=? and guid in({gu}) and t>=? order by t',(rn,st)): ms[g].append((t,x/100,y/100,z/100,hp,mh))
        end={}; kicked={}
        for t,g,ty,j in ev:
            if ty=='enemy_cast': end[j['cast_id']]=t
            if ty=='interrupt_outcome' and j.get('result')=='interrupted': kicked[j['cast']]=(t,g,j.get('kick_spell'))
        hits=C.defaultdict(list)
        for t,g,u,sp,hr,ab,mh,kl in d.execute(f'select t,guid,source,spell,health_removed,absorbed,max_hp,killed from damage_taken where run_id=? and guid in({gu}) and t>=?',(rn,st)):
            if sp in SPELLS: hits[sp].append((t,g,u,((hr or 0)+(ab or 0))/max(1,mh or 1),kl))
        for t,g,ty,j in ev:
            if ty!='enemy_cast_begin' or j['spell'] not in SPELLS: continue
            c=j['cast_id']; cx,cy=j['caster_x'],j['caster_y']
            mem={}
            for g_,(sp,ro,n) in G.items():
                q_=ms[g_]; ix=bisect.bisect_right(q_,(t+300,))-1
                if ix<0: continue
                scale=1
                mem[n]=dict(spec=sp,role=ro,x=q_[ix][1],y=q_[ix][2],hp=q_[ix][4],mh=q_[ix][5],dt=t-q_[ix][0])
            row=dict(set=s,inst=i,party=party,route=route,t=round((t-st)/1000,1),tms=t,entry=j['caster_entry'],guid=j['caster_guid'],spell=j['spell'],cast=c,ms=j['cast_ms'],x=cx,y=cy,nearest=j.get('nearest_yd'),vic=j.get('victim_yd'),home=j.get('home_yd'),motion=j.get('motion'),mem=mem)
            if c in kicked: row.update(end='interrupt',after=(kicked[c][0]-t)/1000,by=G.get(kicked[c][1],('pet',))[0],with_=kicked[c][2])
            elif c in end:
                h=[x for x in hits[j['spell']] if end[c]-100<=x[0]<=end[c]+2500]
                row.update(end='completed',after=(end[c]-t)/1000,share=[round(x[3],2) for x in h],kill=sum(1 for x in h if x[4]))
            else: row.update(end='other')
            a=bisect.bisect_left(T,t-300); b=bisect.bisect_right(T,t+max(4500,j['cast_ms']+300)); row['ev']=[]
            for x in ev[a:b]:
                y=x[3]
                if y.get('cast_id')==c or y.get('cast')==c or (x[2]=='order' and y.get('caster_guid',y.get('target_guid'))==j['caster_guid']) or (x[2] in('stop_order','stop_cast','stop_dropped','stop_walk')) or (x[2]=='interrupt_outcome'):
                    if x[2] in('enemy_cast_begin','enemy_cast'): continue
                    row['ev'].append((round((x[0]-t)/1000,2),G.get(x[1],('',))[0],x[2],y))
            # last interrupts of each member, 30 s back
            row['kicks']=[(round((x[0]-t)/1000,1),G.get(x[1],('pet',))[0],x[3].get('spell'),x[3].get('victim_guid'),x[3].get('result')) for x in ev[bisect.bisect_left(T,t-24000):b] if x[2]=='interrupt_outcome']
            rows.append(row)
        print(s,i,route,len(rows),flush=True)
pickle.dump(rows,open(sys.argv[1],'wb'))
