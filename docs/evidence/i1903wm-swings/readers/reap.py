"""reap.py ARCHIVE [LO HI]: Reap the Storm 446005 hits (of a cast that is not Bladestorm's) on creatures the tank had not hit before, per key; swings of creatures at the Arms Warrior; casts the area gate refused for Execute."""
from common import *
import collections
lo,hi=(float(sys.argv[2]),float(sys.argv[3])) if len(sys.argv)>3 else (0,1e9)
tot=collections.Counter(); keys=0
for k,(l,run,inst,s,e) in KEYS.items():
    keys+=1; t,a=guids(k,250)[0],guids(k,71)[0]; first={}
    A,B=s+int(lo*1000),min(e,s+int(hi*1000))
    for x,tg in c.execute("select t,target from damage_done where guid=? and run_id=? and amount>0 order by t",(t,run)): first.setdefault(tg,x)
    for sp in (446005,260798):
        for x,tg in c.execute("select t,target from damage_done where guid=? and run_id=? and spell=? and t between ? and ?",(a,run,sp,A,B)):
            tot[sp,'hits']+=1; tot[sp,'before the tank']+=first.get(tg,9e18)>x
    tot['swings at Arms']+=c.execute("select count(*) from damage_taken where guid=? and run_id=? and kind='melee' and t between ? and ?",(a,run,A,B)).fetchone()[0]
    for x,g,p in rows(k,'pull','open_refused',A,B): tot['open_refused',p.get('spell') if p.get('spell') in (163201,281000,845) else 'other']+=1
print(keys,'keys',{str(k):round(v/keys,2) for k,v in tot.items()})
