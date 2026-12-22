"""arc.py DB:RUN SPELL SUFFIX..: every completed cast of the spell: its begin, the kicks of the party in the 25 s before (member, spell cast at, seconds before) and the interrupt lines during the cast"""
import sys; sp=int(sys.argv.pop(2)); from heart import *
for s in sys.argv[2:]:
    try: P=party(s)
    except StopIteration: continue
    if not P: continue
    B={}
    K=[(t,m,ty,d) for t,m,f,ty,d,x,y in rows(P,['rotation','interrupt','controller']) if 'nterrupt' in f+ty or 'kick' in ty or d.get('kind')=='interrupt']
    for t,ty,p in c.execute("select t,type,payload from event where run_id=? and feature='timeline' and type in('enemy_cast_begin','enemy_cast') and t between ? and ? and payload like ?",(r,P['T'],P['end'],f'%"spell":{sp},%')):
        d=json.loads(p); t=(t-P['T'])/1e3
        if d['instance_id']!=P['inst']: continue
        if ty=='enemy_cast_begin': B[d['caster_guid']]=(t,d)
        else:
            b,q=B.get(d['caster_guid'],(t-2,{}))
            print(f"{s} +{P['lv']} done {t:.1f} begun {b:.1f} by {d['caster_guid']} nearest {q.get('nearest_yd',0):.0f} yd")
            for kt,m,ty,k in K:
                if b-14<kt<t+.2: print(f"     {kt:.1f} {m} {ty} "+' '.join(f'{a}={k[a]}' for a in k if a in('result','outcome','why','reason','spell','state','target_guid','cast','cast_spell','kick','cooldown_ms','yd','remaining_ms','bot'))[:170])
