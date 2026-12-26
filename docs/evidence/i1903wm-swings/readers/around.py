"""around.py ARCHIVE KEY SECOND BEFORE AFTER: every row time of every table for the key's instance in the span, the gaps between updates, and the hits taken."""
from common import *
label, at, b, a = sys.argv[2], *map(float, sys.argv[3:6])
k = next(i for i, v in KEYS.items() if v[0] == label); _, run, inst, start, end = KEYS[k]
lo, hi = start + int((at-b)*1000), start + int((at+a)*1000); G=",".join(map(str,guids(k)))
T={}
for tab,cond in (("damage_done",f"guid in ({G})"),("damage_taken",f"guid in ({G})"),("damage_white",f"guid in ({G})"),("heal_done",f"guid in ({G})"),("member_sample",f"guid in ({G})"),("member_aura",f"guid in ({G})"),("creature_sample",f"instance_id={inst}"),("event_row",f"guid in ({G})")):
    try:
        for t,n in c.execute(f"select t,count(*) from {tab} where run_id=? and t between ? and ? and {cond} group by t",(run,lo,hi)): T.setdefault(t,{})[tab]=n
    except Exception as x: print(tab,x)
u={i:(n,g[-6:]) for i,g,n in c.execute("select id,guid,name from unit")}
p=None
for t in sorted(T):
    h=c.execute(f"select guid,source,spell,outcome,health_removed,absorbed,hp,max_hp from damage_taken where run_id=? and t=? and guid in ({G})",(run,t)).fetchall()
    if (p and t-p>=150) or h: print(f"{sec(k,t):8.3f} gap {t-p if p else 0:5d}", {x.replace('damage_','d_'):n for x,n in T[t].items()} if p and t-p>=150 else '')
    for g,s,sp,o,r,ab,hp,mx in h: print("        ",SPEC[MEMBERS[g][2]],u.get(s),sp,o,(r or 0)//1000,'abs',(ab or 0)//1000,f"{100*(hp or 0)/max(1,mx or 1):.0f}%")
    p=t
