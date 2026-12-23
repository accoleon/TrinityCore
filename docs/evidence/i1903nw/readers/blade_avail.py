# creatures a self-centred area strikes as a share of the creatures the whole party strikes in the same 4 s
import sys; sys.path[:0]=['/tmp/nw/r']
from st import *
def series(p,ids,gap=1.6,mx=7.5):
    h=[x for x in p['d'] if x[1] in ids];o=[];i=0
    while i<len(h):
        t=h[i][0];e=t;w=[]
        for x in h[i:]:
            if x[0]-e>gap or x[0]-t>mx: break
            e=x[0];w.append(x)
        o.append((t,e,w));i+=len(w)
    return o
for s,nm,ids,gap,mx in(('Warrior-Arms','Bladestorm',{50622},1.6,7.5),('Warrior-Arms','Cleave',{845},.3,.4),('Rogue-Subtlety','Black Powder',{319175},.3,.4),('Rogue-Subtlety','Secret Technique',{282449},.5,1.2),('Rogue-Subtlety','Shuriken Storm',{197835},.3,.4),('Shaman-Elemental','Earthquake',{77478},1.2,6.5)):
    for g,parties in(('logs',[X for r,X in D['ref'].items() if s in X and r!='27596246']),('ours',list(D['ours'].values()))):
        R=[]
        for X in parties:
            alld=sorted((x[0],x[4]) for p in X.values() for x in p['d'] if x[5] not in BOSS); T=[a[0] for a in alld]
            for t,e,w in series(X[s],ids,gap,mx):
                if any(x[5] in BOSS for x in w): continue
                m={a[1] for a in alld[bisect.bisect_left(T,t-1):bisect.bisect_right(T,max(e,t+2)+1)]}
                R.append((len({x[4] for x in w}),len(m)))
        big=[r for r in R if r[1]>=8]
        print(s[:7],nm,g,'n',len(big),'struck %.1f of %.1f: %.2f'%(S.mean(a for a,b in big),S.mean(b for a,b in big),sum(a for a,b in big)/sum(b for a,b in big)),'under half %.0f%%'%(100*sum(a<.5*b for a,b in big)/len(big)))
