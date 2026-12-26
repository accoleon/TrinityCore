"""packs.py ARCHIVE: per key, for 90 to 230 s: seconds the puller stood waiting for the healer, the largest number of creatures in combat at once, the damage the Paladin lost, deaths."""
from common import *
for k,(l,run,inst,s,e) in KEYS.items():
    h=next(g for g in MEMBERS if g in guids(k) and SPEC[MEMBERS[g][2]]=='Holy')
    w=0; b=None
    for t,_,p in rows(k,'pull','chain',s,s+230000):
        if p.get('result')=='healer_wait': b=t
        elif p.get('result')=='healer_wait_end' and b: w+=(t-b)/1000; b=None
    n=[(p.get('fighting') or 0,round(sec(k,t))) for t,_,p in rows(k,'pull','stand_pack',s+90000,s+230000)]
    q=c.execute("select sum(health_removed) from damage_taken where run_id=? and guid=? and t between ? and ?",(run,h,s+90000,s+230000)).fetchone()[0] or 0
    d=[f"{MEMBERS[g][1][:3]}@{sec(k,t):.0f}" for t,g,_ in rows(k,'death','died',s,s+230000)]
    print(l,f"waited {w:.1f} s | most in combat {max(n,default=None)} | Paladin lost {q/1e6:.1f} M | deaths {d}")
