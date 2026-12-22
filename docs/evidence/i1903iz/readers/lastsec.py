"""lastsec.py PULLS.pkl PARTY ROLE FROM TO: every hit, health and own defensive of a member in a window."""
import pickle,sys
f,pa,ro,a,b=sys.argv[1:];a=float(a);b=float(b)
for p in pickle.load(open(f,'rb')):
    if p['party']!=pa or p['nth']!=1: continue
    E=[(x,f"{s2:.0%}" if 0 else f"hit {sp} orig {o:.2f} took {t:.2f} abs {ab:.2f} hp {h:.2f}") for x,s,sp,o,t,ab,h,k in p['taken'] if s==ro and a<x<b for s2 in(0,)]
    E+=[(x,'OWN '+k) for x,s,k in p['own'] if s==ro and x<b and x>a-60]+[(x,'RAID '+k) for x,s,k in p['raid'] if a<x<b]+[(x,'DIED '+s) for x,s in p['died'] if a<x<b]
    for x,t in sorted(E): print(f"{x:6.1f} {t}")
