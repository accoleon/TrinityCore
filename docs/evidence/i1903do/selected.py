"""selected.py HI NAME=DB...: target changes a minute of the melee damage dealers, seconds 0..HI, per route, median (range) of its copies: every change of the
creature an auto attack lands on / those with an `attack` row of the member (a selected target) since the swing before."""
import sqlite3,sys,statistics as st
from collections import defaultdict
N={241808,241813,241814,241816,241809,245855,245567}; TH={250,268,104,66,73,581,65,264,105,256,257,270,1468}
HI=int(sys.argv[1]); out=defaultdict(dict)
for a in sys.argv[2:]:
    w,db=a.split('='); q=sqlite3.connect(f'file:{db}?mode=ro',uri=True); U={i:e for i,e in q.execute("select id,entry from unit")}; r=defaultdict(list)
    for k,route,s in q.execute("select id,route,started_ms from keystone_run").fetchall():
        ch=sel=0; m=0.0
        for g,spec in q.execute("select guid,spec from keystone_member where keystone_run=?",(k,)).fetchall():
            if spec in TH: continue
            rows=[(t,u) for t,u in q.execute("select t,target from damage_white where guid=? and t between ? and ? order by t,id",(g,s,s+HI*1000)) if U[u] in N]
            if len(rows)<10: continue
            att=[t for t,p in q.execute("select t,payload from event_row where guid=? and feature='target' and type='assist'",(g,)) if '"what":"attack"' in p]
            for (a0,b0),(a1,b1) in zip(rows,rows[1:]):
                if a1-a0<8000:
                    m+=(a1-a0)/60000
                    if b0!=b1: ch+=1; sel+=any(a0-800<=x<=a1 for x in att)
        r[route].append((ch/m,sel/m))
    for route,v in r.items(): out[route][w]=v
f=lambda v:f"{st.median(v):.1f} ({min(v):.1f}-{max(v):.1f})"
ws=[a.split('=')[0] for a in sys.argv[2:]]
print("| route | "+" | ".join(f"{w} all / selected" for w in ws)+" |\n|---|"+"---|"*len(ws))
for route in sorted(out): print(f"| {route} | "+" | ".join(f(list(x[0] for x in out[route][w]))+" / "+f(list(x[1] for x in out[route][w])) for w in ws)+" |")
