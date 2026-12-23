"""healer's open Echoing Mauls at +24: seconds since each cooldown that could have covered it was used"""
import io,contextlib
with contextlib.redirect_stdout(io.StringIO()):
    import ourcov
O=ourcov.O
W={498:42,642:210,31821:180,97462:180,6940:120,432459:0,432472:0,118038:120}
for h in ourcov.H:
    if h[3]!=1242887 or h[2]!='HP' or h[7]or h[8].get(432607,0)>=8: continue
    k=next(k for k in O if k[0]==h[0]); ev=[e for kk in O if kk[0]==h[0] for e in O[kk]]
    s=[]
    for sp,n in((498,'DivProt'),(642,'DivShield'),(31821,'AuraMast'),(97462,'Rally')):
        q=[(t) for t,w,f,ty,x,y,p in ev if t<=h[1] and p.get('spell')==sp and(ty=='cast_verified' or ty=='order' and p.get('state')in('landed','fired'))]
        s.append(f"{n} {'never' if not q else round(h[1]-max(q))}")
    print(h[0],round(h[1],1),f"took {h[4]:.0f}% absorbed {h[5]:.0f}% before {h[6]:.0f}%",'DIED' if h[9] else '','|',', '.join(s))
