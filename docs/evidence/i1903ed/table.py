import sys,collections
from replay import *
rule=Rule(); tot=collections.Counter()
def gain(rec,ts,act=False):
    """0.3 of the damage the party dealt in the 40 s after a cast, the actual haste's share taken out."""
    al=[x[0] for x in rec.o['lust'] if not x[1].get('what')]; s=0
    for t in ts:
        for k in range(40):
            d=rec.dealt(t+k,t+k+1)
            if any(a<=t+k<a+40 for a in al): d/=1.3
            s+=.3*d
    return s/1e6
rows=[]
for d in('df','dg'):
    for k,o in build(d).items():
        if not o['dmg']: continue
        rec=PartyRec(o); tr=[]; c=run(rec,rule,tr)
        act=[x[0] for x in o['lust'] if not x[1].get('what')]; end=rec.dt[-1]
        f=rec.fights(); f0=f[0][0]
        def n(t): 
            s=rec.struck(t,t+10); return len(s)
        ga,gr=gain(rec,act),gain(rec,[x[0] for x in c]); tot[d,'a']+=ga; tot[d,'r']+=gr; tot[d,'na']+=len(act); tot[d,'nr']+=len(c); tot[d,'p']+=1; tot[d,'better']+=gr>ga*1.03; tot[d,'worse']+=gr<ga*.97
        name='i1903'+d+f" run {k[0]} {o['members'][0][-2:]}"
        print(f"{name} first fight {f0:.0f}, end {end:.0f} | cast "+', '.join(f"{t:.0f}s/n{n(t)}/{rec.dealt(t,t+40)/1e6:.0f}M" for t in act)+" | rule "+', '.join(f"{t:.0f}s/n{n(t)}/{rec.dealt(t,t+40)/1e6:.0f}M" for t,_,r in c)+f" | haste gain {ga:.0f}M -> {gr:.0f}M")
        if '-v' in sys.argv:
            last=None
            for t,na,r,tk,fo in tr:
                key=(na>0,r['cast'],r['next'])
                if key!=last: print('      ',t,'n',na,'taken',tk,'forced',fo,{q:r[q] for q in('cast','worth','castw','holdw','next','nextin','nextw','sec')},' '.join(r['ahead'][:7])); last=key
print(dict(tot))
