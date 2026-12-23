"""area casts that strike nothing in the 1.2 s round them, a key: casts, empty ones, and by seconds with 8+ alive"""
import sys,bisect,collections as C; sys.path.insert(0,'qg'); import lib
S=lib.load('qz.pkl'); G=lib.groups(S)
Q=[("Subtlety",197835,(197835,)),("Subtlety",319175,(319175,)),("Arms",845,(845,)),("Blood",50842,(50842,)),("Subtlety",280719,(280720,282449)),("Holy",415091,(415091,)),("Arms",446035,(50622,))]
for sp,c,hs in Q:
    o=[]
    for g,ss in G.items():
        n=e=b=0
        for x in ss:
            T=sorted(d[0] for d in x.s['d'] if d[1]==sp and d[2] in hs)
            for t,s in x.s['c'][sp]:
                if s!=c: continue
                n+=1; i=bisect.bisect_left(T,t-1.3)
                if i>=len(T) or T[i]>t+1.2: e+=1; b+=len(x.alive[int(t)])>=8
        o.append(f"{g} {n/len(ss):.0f} casts, {e/len(ss):.1f} empty ({b/len(ss):.1f} at 8+)")
    print(sp,c,' | '.join(o))
