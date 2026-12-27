"""stormheld.py logs|SET...: members other than tank and healer held in a Glacial Tomb while Harsh Winds 1252825 strikes them (two ticks and more in the hold): seconds, least health, yards to the healer, whether the winds strike
the healer too, freeing casts, healing taken (logs: every heal; archives: none stored), dead."""
import sys,pickle,math
from held import *
for a in sys.argv[1:]:
    n=0;out=[]
    for lab,S,H,F in sets(a):
        n+=1;he=S['healer'];ks={g:[x[0] for x in S['pos'].get(g,[])] for g in S['members']};q=lambda g,t:at(S['pos'].get(g,[]),ks[g],t)
        R=pickle.load(open(W+'logs/root-'+lab[:8]+'.pkl','rb'))['heal'] if a=='logs' else []
        for g,v in H.items():
            if g in(he,S['tank']): continue
            for x,y in v:
                w=[r[0] for r in S['taken'] if r[1]==g and r[4]==1252825 and x<=r[0]<=y+.3]
                if len(w)<2: continue
                hw=[r[0] for r in S['taken'] if r[1]==he and r[4]==1252825 and x-1<=r[0]<=y+1];p,h=q(g,x),q(he,x);p2,h2=q(g,y),q(he,y)
                hp=[z[3]*100/max(1,z[4]) for z in S['pos'].get(g,[]) if x<=z[0]<=y]
                out.append((lab,round(x,1),S['members'][g][1],'%.1f s'%(y-x),'ticks',len(w),'healer yd',nx(math.dist(p[:2],h[:2]) if p and h else None),nx(math.dist(p2[:2],h2[:2]) if p2 and h2 else None),'healer struck',len(hw),'hp %s min %s'%(nx(p[2] if p else None),nx(min(hp,default=None))),[(round(c[0]-x,1),S['members'][c[1]][1],FREE[c[2]]) for c in F if x-.2<=c[0]<=y+.4 and c[3]==g],'healed by healer %.0f%%'%(100*sum(r[4] for r in R if r[2]==g and r[1]==he and x<=r[0]<=y)/max([z[4] for z in S['pos'].get(g,[])]+[1])) if R else '','DEAD' if any(z==g and x<=d<=y+3 for d,z in S['dead']) else ''))
    print('=====',a,'fights',n,'held in the winds',len(out),'healer struck too in',sum(o[10]>0 for o in out),'dead',sum(o[-1]=='DEAD' for o in out))
    for o in out: print('  ',*o)
