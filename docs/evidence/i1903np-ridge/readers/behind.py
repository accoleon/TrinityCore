# seconds each specialization stands more than 30 yd from the tank while the tank gathers or stands with its pack, a key; ours only. usage: behind.py DB RUN
import sys,sqlite3,collections as C
from parts import *
d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=int(sys.argv[2]); S=C.defaultdict(float); N=C.defaultdict(float); K=C.Counter(); mv=C.defaultdict(float)
for i,r,st,kr in d.execute("select instance_id,route,started_ms,id from keystone_run where run_id=?",(run,)).fetchall():
    x=ours(d,run,i,r,st)
    if not x: continue
    M={g:(s,ro) for g,s,ro in d.execute("select guid,spec,role from keystone_member where keystone_run=?",(kr,))}; t=[g for g in M if M[g][1]=='tank'][0]
    P=C.defaultdict(dict)
    for g,tt,X,Y,hp in d.execute("select guid,t/1000,x,y,hp from member_sample where run_id=? and instance_id=? and t>?",(run,i,st+x['b'][0]*1000)): P[tt][g]=(X/100,Y/100,hp)
    f={int(e[0]+st/1000) for e in x['ev']}
    prev={}
    for tt in sorted(P):
        q=P[tt]
        if t not in q or not q[t][2] or tt not in f: continue
        for g in q:
            if g==t or not q[g][2]: continue
            N[M[g][0]]+=1
            if ((q[g][0]-q[t][0])**2+(q[g][1]-q[t][1])**2)**.5>30:
                S[M[g][0]]+=1
                if g in prev and abs(prev[g][0]-q[g][0])+abs(prev[g][1]-q[g][1])<1.5: mv[M[g][0]]+=1
        prev=q
    for g in M: K[M[g][0]]+=1
for s in sorted(S,key=lambda s:-S[s]/N[s]): print(f"spec {s}: {100*S[s]/N[s]:.0f}% of the fight over 30 yd from the tank, {100*mv[s]/N[s]:.0f}% standing still there ({S[s]/K[s]:.0f} s a key, {K[s]} keys)")
