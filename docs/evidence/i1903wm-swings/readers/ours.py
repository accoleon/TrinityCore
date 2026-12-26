"""ours.py ARCHIVE TAG OUTDIR: per key of the archive the same JSON file as logs.py; stuns are the party's casts of a stunning spell, controlled samples stand beside them."""
from common import *
import os
tag,out=sys.argv[2:4]
u={i:(g,e,n) for i,g,e,n in c.execute("select id,guid,entry,name from unit")}
ROLE={250:'tank',65:'healer'}
FULL={250:"DeathKnight-Blood",65:"Paladin-Holy",71:"Warrior-Arms",262:"Shaman-Elemental",261:"Rogue-Subtlety"}
for k,(l,run,inst,s,e) in KEYS.items():
    G=",".join(map(str,guids(k))); T=lambda t: round((t-s)/1000,3)
    hits=[[T(t),u[so][1],str(so),1 if kd=='melee' else sp,g,(hr or 0)+(ab or 0),hr or 0,oc,mx or 0,hp or 0,int(kd=='periodic'),og or 0] for t,so,sp,kd,g,oc,hr,ab,mx,hp,og in c.execute(f"select t,source,spell,kind,guid,outcome,health_removed,absorbed,max_hp,hp,original from damage_taken where run_id=? and guid in ({G}) and source is not null and t between ? and ? order by t",(run,s,e)) if so in u and not u[so][0].startswith('Player')]
    casts=[[T(t),'cast',g,int(p['spell']) if str(p.get('spell','')).isdigit() else int(re.match(r'\d+',str(p.get('spell') or '0'))[0]) if re.match(r'\d+',str(p.get('spell') or '0')) else 0,p.get('target')] for t,g,p in rows(k,"rotation","cast_verified")]
    pos=collections=None
    P={}
    for t,g,x,y,o,h,m in c.execute(f"select t,guid,x,y,o,hp,max_hp from member_sample where run_id=? and guid in ({G}) and t between ? and ? order by t",(run,s,e)): P.setdefault(str(g),[]).append([T(t),x/100,y/100,o,h,m])
    C={}
    for t,un,x,y,o,h,m,f,sp,tg in c.execute("select t,unit,x,y,o,hp,max_hp,flags,spell,target from creature_sample where run_id=? and instance_id=? and t between ? and ? order by t",(run,inst,s,e)): C.setdefault(str(un),[]).append([T(t),x/100,y/100,o,h,m,f,sp,tg])
    died=[[T(t),g] for t,g,_ in rows(k,"death","died")]
    comb=[[T(b),T(en) if en else None,str(un),u[un][1],bx,by] for un,b,en,bx,by in c.execute("select unit,begin_ms,end_ms,begin_x,begin_y from creature_combat where run_id=? and instance_id=?",(run,inst))]
    json.dump(dict(side='ours',key=f"{tag}-{l}",level=21,players={g:[FULL[MEMBERS[g][2]],ROLE.get(MEMBERS[g][2],'dps')] for g in guids(k)},hits=hits,cc=[],casts=casts,died=died,comb=comb,names={i:v[2] for i,v in u.items()},pos=P,cpos=C),open(f"{out}/{tag}-{l}.json","w"))
    print(tag,l,len(hits),len(casts),len(died),flush=True)
