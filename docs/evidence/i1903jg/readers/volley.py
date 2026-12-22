"""volley.py DB:RUN SUFFIX..: every Poison Spear hit: the volley's snapshot and end, yards from the nearest recorded spot, and what the member did from the snapshot on"""
import sys,math,re; from heart import *
v='-v' in sys.argv
for s in [a for a in sys.argv[2:] if a!='-v']:
    try: P=party(s)
    except StopIteration: continue
    if not P: continue
    SN=[]
    for t,ty,p in c.execute("select t,type,payload from event where run_id=? and t between ? and ? and ((feature='timeline' and type like 'enemy_cast%' and payload like '%\"spell\":1246986%') or payload like '%\"what\":\"spot_snapshot\"%')",(r,P['T'],P['end'])):
        d=json.loads(p)
        if P['inst'] in (d.get('instance_id'),d.get('instance')): SN.append(((t-P['T'])/1e3,ty,d))
    A=rows(P,['damage','avoid','steer','spacing','encounter','owner'])
    for t,m,f,ty,d,x,y in A:
        if not(f=='damage' and ty=='taken' and d.get('spell')==1247030): continue
        sn=[q for q in SN if q[1]=='hazard' and q[0]<t][-2:]; en=[q[0] for q in SN if q[1]=='enemy_cast' and q[0]<t][-1:]
        pts=[(float(a),float(b)) for q in sn for a,b in re.findall(r'\(([-0-9.]+),([-0-9.]+)\)',q[2]['players'])]
        print(f"{s} +{P['lv']} {t:.2f} {m[:4]} at {x:.1f},{y:.1f} snapshots {[round(q[0]-t,2) for q in sn]} elapsed {[q[2]['cast_elapsed_ms'] for q in sn]} cast end {[round(e-t,2) for e in en]} nearest spot {min(math.hypot(x-a,y-b) for a,b in pts) if pts else -1:.1f} yd listed {[m in q[2]['players'] for q in sn]}")
        if v:
            for t2,m2,f2,ty2,d2,x2,y2 in A:
                if m2==m and sn and sn[-1][0]-.1<=t2<=t and f2!='damage' and (f2 in('avoid','owner') or d2.get('caller') or ty2=='move_ability' or f2=='spacing'):
                    print(f"      {t2-t:.2f} {f2}.{ty2} {x2 and round(x2,1)},{y2 and round(y2,1)} "+' '.join(f'{k}={d2[k] if not isinstance(d2[k],float) else round(d2[k],1)}' for k in('what','caller','owner','why','hazard_x','hazard_y','chosen','name','result','dst_x','dst_y') if k in d2)[:170])
