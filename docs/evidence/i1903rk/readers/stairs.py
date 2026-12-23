"""stairs.py set key ...: the tank's group rows from the Sentinel's death to Nalorakk's pull (chains, pulls, overlap answers, passages, gates, holds), T = seconds after the Sentinel's end."""
from lib import *
import sys
db=con(sys.argv[1])
for k in sys.argv[2:]:
    inst=KEYS[k]; pl=players(db,inst); es=encs(db,inst); o=[x for x in es if 'Sentinel' in x[1]][-1][3]; end=min([x[2] for x in es if 'Nalorakk' in x[1]]+[o+700000]); nan=[((x[2]-o)/1000,(x[3]-o)/1000,x[1],x[4]) for x in es if x[2]>o]
    print('=====',k,nan)
    last=None; seen=set()
    for t,g,f,ty,x,y,p in db.execute("select t,guid,feature,type,x,y,payload from event where run_id=2 and guid in (%s) and subsystem='Group' and t between ? and ? and feature in ('pull','passage','gate','hold','run','lead','carry') order by t"%','.join(map(str,pl)),(o,end)):
        d=json.loads(p); r=d.get('result')
        if ty in ('stand_pack','engaged','melee_gate','open_refused','move_refused','capacity','keystone','sync','sight','secure','route_skip','hold_spot','patrol_pass','patrol_stand','patrol','area_hit','approach','drive'): continue
        if pl[g]!='Blood' and not (ty=='pull'): continue
        if ty=='kill': print('%6.1f kill %s'%((t-o)/1000,d.get('entry') or d.get('name'))); continue
        d={a:(round(b,2) if isinstance(b,float) else b) for a,b in d.items() if a not in('group','instance_id','chain','spawn_id','pull_n','name','x','y','z','challenge_mode','map','level','criteria','own_left','trail','wait_idx','stop_yd','tried','blind')}
        print('%6.1f %s.%s %s'%((t-o)/1000,f,ty,json.dumps(d)[:330]))
