"""Where a dealer's living seconds of a stand go: damaging casts, casts of no damage by spell, channels, and time past the global cooldown."""
from common import *
import sys
CH={'Bladestorm':4.5,'Killing Spree':2.2}
HARM={'Arms':{'Execute','Cleave','Mortal Strike','Overpower','Bladestorm','Colossus Smash','Heroic Strike','Slam','Thunder Clap','Rend','Whirlwind','Skullsplitter','Demolish','Impending Victory','Ravager'},
'Feral':{'Swipe','Rake','Ferocious Bite','Shred','Primal Wrath','Ravage','Frantic Frenzy','Feral Frenzy','Rip','Thrash','Moonfire','Convoke the Spirits'},
'Outlaw':{'Sinister Strike','Between the Eyes','Dispatch','Pistol Shot','Blade Flurry','Blade Rush','Coup de Grace','Killing Spree','Shiv','Ambush'}}
def go(side,sp,N):
    T=C.Counter(); sec=0; U=C.Counter(); un=C.Counter(); H=C.Counter(); idle=[]
    for s in side:
        h,big,W=crowd(s)
        if not W: continue
        S=[(W[0][0],W[0][0]+N)] if N else W
        for p in [q for q,v in s['who'].items() if v==sp]:
            q=[c for c in s['P'] if c[1]==p and c[3] not in OFF]
            g=[b[0]-a[0] for a,b in zip(q,q[1:])]
            for a0,b0 in S:
                L=[x for x in range(a0,b0) if alive(s,p,x+.5)]; sec+=len(L); Ls=set(L)
                for i,(c,n) in enumerate(zip(q,q[1:])):
                    if int(c[0]) not in Ls: continue
                    end=min(n[0],b0,*(d for d,_ in s['dead'][p] if d>c[0])) if s['dead'][p] else min(n[0],b0)
                    dur=end-c[0]
                    loc=sorted(x for x in g[max(0,i-6):i+7] if .55<x<1.7); base=loc[len(loc)//4] if loc else 1.0
                    if c[3] in CH: use=min(dur,CH[c[3]])
                    else: use=min(dur,base)
                    if c[3] in HARM[sp]: T['damaging casts']+=use; H[c[3]]+=1
                    else: T['other casts']+=use; U[c[3]]+=use; un[c[3]]+=1
                    ex=dur-use; T['past the global cooldown']+=ex
                    if ex>.15: idle.append(ex)
    return T,sec,U,un,H,idle
if __name__=='__main__':
    for sp in('Arms','Feral','Outlaw'):
        for N in(34,60,0):
            for nm,side in(('+24',(r for r in refs() if r['level']==24)),('ours',ours())):
                T,sec,U,un,H,idle=go(side,sp,N)
                print(sp,N or 'crowd',nm,'living',sec,{k:'%.0f%%'%(100*v/sec) for k,v in T.items()},'harm/min %.1f'%(60*sum(H.values())/sec),'| other:',', '.join('%s %.1f/min %.1f%%'%(k,60*un[k]/sec,100*v/sec) for k,v in U.most_common(9)),'| idle parts: <.5 %.1f%% .5-1.5 %.1f%% >1.5 %.1f%%'%tuple(100*sum(x for x in idle if a<=x<b)/sec for a,b in((0,.5),(.5,1.5),(1.5,99))))
