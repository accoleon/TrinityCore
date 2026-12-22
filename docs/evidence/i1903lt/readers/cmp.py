"""cmp.py SPEC KIND LO HI [min%] : the log per ability: damage unmitigated non-crit median by targets per volley."""
import sqlite3,json,sys,collections as C,statistics as st
c=sqlite3.connect('file:/tmp/lt-ref.sqlite?mode=ro',uri=True); spec,kind,lo,hi=sys.argv[1],sys.argv[2],float(sys.argv[3]),float(sys.argv[4])
G=C.defaultdict(list); tot=0
for t,pet,ab,nm,am,un,ov,abs_,hit,tick in c.execute("select t,pet>0,ab,name,amount,unmit,over,absorbed,hit,tick from ev where spec=? and kind=? and t between ? and ? order by t",(spec,kind,lo,hi)):
    G[(ab,nm,pet)].append((t,(am or 0)+(abs_ or 0),un or (am or 0)+(ov or 0)+(abs_ or 0),hit)); tot+=(am or 0)+(abs_ or 0)
for k,L in sorted(G.items(),key=lambda x:-sum(y[1] for y in x[1])):
    s=sum(y[1] for y in L)
    if s<tot*.012: break
    V=[];
    for e in L:
        if V and e[0]-V[-1][0][0]<=.05: V[-1].append(e)
        else: V.append([e])
    by=C.defaultdict(list)
    for v in V:
        n=len(v); b=1 if n==1 else 3 if n<=3 else 5 if n<=5 else 8 if n<=8 else 12 if n<=12 else 20
        by[b]+=[e[2] for e in v if e[3]==1]
    print(f"{k[0]:8} {(k[1] or '?')[:26]:26} {'pet' if k[2] else '   '} {100*s/tot:5.1f}% n {len(L):5} crit {sum(e[3]==2 for e in L)/len(L):.2f} volley {len(L)/len(V):4.1f} | unmit by targets",{b:(len(v),round(st.median(v))) for b,v in sorted(by.items()) if v})
