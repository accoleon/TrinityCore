"""hits per area strike against the creatures the party strikes in the 2 s round it (8 or more of them)"""
import sys,collections as C,statistics as st; sys.path.insert(0,'qg'); import lib
S=lib.load('qz.pkl'); G=lib.groups(S)
Q=[("Arms",845,"Cleave"),("Arms",315961,"Dreadnaught"),("Arms",50622,"Bladestorm"),("Arms",446005,"Reap"),("Arms",1300660,"ConcSlam"),("Arms",388539,"x")]
for sp,a,n in Q:
    o=[]
    for g,ss in G.items():
        R=[];H=[];T=0;P=0
        for x in ss:
            tr=set(x.trash)
            al={}
            cl=[]
            for d in x.s["d"]:
                if d[1]==sp and d[2]==a and int(d[0]) in tr and (not d[8] or a!=50842):
                    if cl and d[0]-cl[-1][0]<.12: cl[-1][1].add(d[5]); cl[-1][2]+=1
                    else: cl.append([d[0],{d[5]},1])
            for t,h,k in cl:
                i=int(t); A=set()
                for j in (i-1,i,i+1):
                    for s in lib.SPECS: A|=x.hit[s][j]
                A={q for q in A if q in x.alive[i]}
                if len(A)>=8: R.append(len(h)/len(A)); H.append(k); P+=len(A)
        o.append(f"{g} n{len(R)//len(ss)} share {st.mean(R):.2f} p25 {sorted(R)[len(R)//4]:.2f} hits {st.mean(H):.1f}/{P/len(R):.1f}" if R else f"{g} -")
    print(f"{n:15}"," | ".join(o))
