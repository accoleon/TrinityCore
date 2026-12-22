"""ex.py CAUSE-RE [N] [spec]: the largest stretches of a cause with the member's rows round them."""
import sys,re;from cause import *
r,o=pickle.load(open(Path(__file__).parent/'gaps.pkl','rb')); L=[]
for x in o:
    if x['spec']=='Subtlety' or x['alive']<5 or (len(sys.argv)>3 and sys.argv[3] and x['spec']!=sys.argv[3]): continue
    for k,s,a in causes(x):
        if re.search(sys.argv[1],k): L.append((s,a,x,k))
L.sort(key=lambda z:-z[0]); print(len(L),'cases',round(sum(l[0] for l in L)),'s; >1.5s:',round(sum(l[0] for l in L if l[0]>1.5)))
SK=int(sys.argv[4]) if len(sys.argv)>4 else 1
for s,a,x,k in L[::SK][:int(sys.argv[2]) if len(sys.argv)>2 else 3]:
    print(f"\n=== {x['run']} {x['party']} {x['spec']} {x['guid']} {x['sec']} t={a:.1f} {k} {s:.1f}s  ms={x['t0']+a*1000:.0f}")
    for t,kk,p,px,py in x['ev']:
        if a-1.5<=t<=a+max(s,3)+1.5 and not re.match('resource|rotation.cast_ver|cooldown|damage|aura|heal|defensive.eval',kk): print(f"   {t-a:6.1f} {kk} ({px},{py}) {p[:330]}")
