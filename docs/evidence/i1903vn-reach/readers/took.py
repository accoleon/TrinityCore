"""took.py ARCHIVE KEY LO HI [SPEC]: the hits a member took second by second, its casts and heals got."""
from reach import *
label,lo,hi=sys.argv[2],int(sys.argv[3]),int(sys.argv[4]); sp=int(sys.argv[5]) if len(sys.argv)>5 else 65
k=next(i for i,v in KEYS.items() if v[0]==label); run,s0=KEYS[k][1],KEYS[k][3]; g=guids(k,sp)[0]
U=dict((i,(n,e)) for i,n,e in c.execute("select id,name,entry from unit"))
ev=collections.defaultdict(list)
for t,src,spl,hr,ab,hp,mx in c.execute("select t,source,spell,health_removed,absorbed,hp,max_hp from damage_taken where run_id=? and guid=? and t between ? and ?",(run,g,s0+lo*1000,s0+hi*1000)):
    if hr or ab: ev[int(sec(k,t))].append(f"-{(hr or 0)/1e3:.0f}k(abs {(ab or 0)/1e3:.0f}) {U.get(src,('?',0))[0]}/{spell(spl)}")
last=None
for t,sl,fl in c.execute("select t,spell,flags from member_sample where run_id=? and guid=? and t between ? and ? order by t",(run,g,s0+lo*1000,s0+hi*1000)):
    if sl and sl!=last: ev[int(sec(k,t))].append("CAST "+spell(sl))
    last=sl
for t,who,sl,tg,eff in c.execute("select t,guid,spell,target,effective from heal_done where run_id=? and t between ? and ? and guid in (%s)"%",".join(map(str,guids(k))),(run,s0+lo*1000,s0+hi*1000)):
    n=MEMBERS.get(tg) or U.get(tg)
    if who==g and eff and eff>60000: ev[int(sec(k,t))].append(f"heals {str(n)[:40] if n else tg} {eff/1e3:.0f}k {spell(sl)}")
for s in sorted(ev): print(s,"; ".join(ev[s]))
