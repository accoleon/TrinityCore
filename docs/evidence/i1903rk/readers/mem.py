"""mem.py set key pull-number sec sec Members: a member's rows about a Sentinel pull, casts and hits left out."""
from lib import *
import sys
from floor import out
s,k,n,a,b,who=sys.argv[1],sys.argv[2],int(sys.argv[3]),float(sys.argv[4]),float(sys.argv[5]),sys.argv[6].split(',')
db=con(s); pl=players(db,KEYS[k]); e=[x for x in encs(db,KEYS[k]) if 'Sentinel' in x[1]][n]; o=e[2]
CX,CY,R=4571.2,-5228.1,29
for t,g,sub,f,ty,x,y,p in db.execute("select t,guid,subsystem,feature,type,x,y,payload from event where run_id=2 and guid in (%s) and t between ? and ? and feature not in ('damage','heal','aura','resource','facing') order by t"%','.join(str(g) for g,q in pl.items() if q in who),(o+a*1000,o+b*1000)):
    if ty in ('stand_pack',): continue
    print('%6.1f %-5s %3.0f %s.%s.%s by %s'%((t-o)/1000,pl[g],out(x or 0,y or 0),sub,f,ty,p[:int(sys.argv[7]) if len(sys.argv)>7 else 260]))
