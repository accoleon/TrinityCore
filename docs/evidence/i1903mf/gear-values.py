"""Per wearer: the noncritical hits and heals, and the buff applications, of the gear effects in a bots-events file.
usage: after.py FILE MINUTES"""
import sqlite3,json,sys,statistics as st
from collections import defaultdict
c=sqlite3.connect('file:%s?mode=ro'%sys.argv[1],uri=True); mins=float(sys.argv[2])
W=[1286970,1263002,1287663,1287665,1287908,1306635,1306639,1306604,1306624,1305921,1310089,1310209,1310090,1310210]
N={g:(n,k) for g,n,k in c.execute('select guid,name,class from bot')}
d=defaultdict(list); a=defaultdict(int)
for t,g,sub,f,ty,p in c.execute("select t,guid,subsystem,feature,type,payload from event where subsystem='Combat'"):
    j=json.loads(p); s=j.get('spell')
    if f in('damage','heal') and ty=='done' and g in N: d[(N[g][0],f,s,bool(j.get('crit') or j.get('critical')))].append(j.get('amount',0))
print(c.execute("select payload from event where subsystem='Combat' and feature='damage' and type='done' limit 1").fetchone())
print(c.execute("select payload from event where subsystem='Combat' and feature='heal' and type='done' limit 1").fetchone())
for k,L in sorted(d.items(),key=str):
    if k[2] in W or '-a' in sys.argv: print(k,len(L),'per min %.1f'%(len(L)/mins),'median %d min %d max %d'%(st.median(L),min(L),max(L)))
