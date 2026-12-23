import replay as R, math, sys, pickle, collections as C
F=R.load('no'); R.health(F)
tree=R.lib('tree'); key=R.lib('keys','88ea960363c')
def tests(f):
    T=R.targets(f); out=[]
    out.append(('as met',T))
    # yearlings that give nothing: another entry with the same rates
    R.SEED[999]=R.SEED[241809]; 
    out.append(('no enrage',[[t[0],999 if t[1]==241809 else t[1]]+t[2:] for t in T]))
    return out
for f in F:
    n=sum(1 for t in R.targets(f) if t[1]==241808)
    y=sum(1 for t in R.targets(f) if t[1]==241809)
    if n<2: continue
    r=[]
    for name,T in tests(f):
        for L,l in((key,'keys'),(tree,'tree')):
            x,o=R.project(L,f,T,cut=False); r.append(f'{l} {name}: {x:.2f} tank {1-math.exp(-o[0]):.2f} kill {o[2]:.0f} stacks {o[5]:.0f}')
    print(f"+{f['level']} {f['group'][-1]} at {f['at']:.0f} s fight {f['o']['fight_s']:.0f} {f['o']['outcome']} M {n} y {y} all {len(R.targets(f))} | decided {f['d']['proj_death_chance']:.2f} | tank first death/save",[ (round(x[0]),x[1],x[2]) for x in sorted(f['deaths']+f['saved'])][:3],'|',' | '.join(r))
