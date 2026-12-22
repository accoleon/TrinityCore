"""After each Provoke of our tank aimed at a creature on another member: whom does that creature entry swing at next (the first swings of the creature that was hitting the member)?"""
import sqlite3,json,collections
T=collections.Counter(); lat=[]
for s in ['dd','df','dg','dn','dj']:
    c=sqlite3.connect(f'file:{s}.sqlite?mode=ro',uri=True); b={g:(n,k) for g,n,k in c.execute('select guid,name,class from bot')}
    for tk,(n,k) in b.items():
        if k!=10: continue
        ids=[g for g,(m,_) in b.items() if m[-2:]==n[-2:]]; idn={b[g][0]:g for g in ids}
        P=[(r,t,json.loads(p)) for r,t,p in c.execute(f"select run_id,t,payload from event where guid={tk} and map=2825 and subsystem='Combat' and feature='rotation' and type='cast_unverified' and json_extract(payload,'$.spell')=115546")]
        P=[(r,t-q.get('read_ms',400),q) for r,t,q in P]
        P=[p for p in P if 'target_entry' in p[2]]
        for r,t,q in P:
            sw=[(a,g,json.loads(p)) for a,g,p in c.execute(f"select t,guid,payload from event where run_id={r} and guid in ({','.join(map(str,ids))}) and subsystem='Combat' and feature='damage' and type='taken' and t between {t-6000} and {t+6000} and json_extract(payload,'$.spell')=0 and json_extract(payload,'$.source_entry')={q['target_entry']} order by t")]
            gu={x[2]['source_guid'] for x in sw}
            on=next((x[1] for x in reversed(sw) if x[0]<=t),None) or next((x[1] for x in sw if x[0]>t),None)
            if on==tk: T['on the tank already or taken before its first swing']+=1; continue
            if len(gu)!=1: T['no single creature']+=1; continue
            g=gu.pop(); aft=[(a-t,x) for a,x,z in sw if z['source_guid']==g and a>t]
            if not aft: T['no swing after']+=1; continue
            T['first swing after: '+('tank' if aft[0][1]==tk else 'the same member' if aft[0][1]==on else 'another')]+=1
            if aft[0][1]==on: lat.append(aft[0][0]); T['  then: '+('tank' if len(aft)>1 and aft[1][1]==tk else 'not tank' if len(aft)>1 else 'none')]+=1
print(T); lat.sort(); print('ms from the Provoke to the swing on the same member',lat)
