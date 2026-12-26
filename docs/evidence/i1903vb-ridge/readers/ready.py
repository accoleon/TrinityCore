"""ready.py SET...: every death at the pack with what stood ready ([healer guid, spell, ms left]), Forbearance 25771 on the member, health over 6 s."""
import sys
from ev import *
for d in sys.argv[1:]:
    for S in base.keys(d):
        lo,hi,end=fight(S)
        for t,g in S['dead']:
            if not lo-8<=t<=end+3: continue
            p=next(p for x,h,f,ty,p in S['ev'] if h==g and ty=='died' and abs(x-t)<.05)
            hp=[(round(x[0]-t,1),round(100*x[3]/x[4])) for x in S['pos'][g] if t-6<=x[0]<=t and x[4]]
            fb=[a for a in S['aura'] if a[1]==g and a[2]==25771 and a[0]<t]
            print(d,S['label'],round(t,1),S['members'][g],'killer',p.get('killer_name'),'own',[(o[0],round(o[1]/1e3)) for o in p['ready']['own']],'ext',[(o[1],round(o[2]/1e3)) for o in p['ready']['externals']],'Forbearance',fb[-1][3] if fb else 'none','hp',hp[::2])
