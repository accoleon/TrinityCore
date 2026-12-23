"""terms.py: per archive the measured sum of the squared loss beyond the healing against the projected one, over the seconds each gather had, and the deaths per unit of it."""
import sys, math, collections as C, statistics as st
import replay as R
D=R.D
def m5(v,i): return sum(v[max(0,i-4):i+1])/5
def meas(f):
    """measured: mean over the 4 others' (and tank) of sum over seconds of ((loss5-heal5)+/pool)^2; and first moments"""
    end=int(min([d[0] for d in f['deaths']]+[len(f['t_raw'])])); o=t=0.0; lo=lt=ho=ht=0.0; sp=0.0; no=0
    for m,(L,H,mx) in f['by'].items():
        mx=mx or 1.05e6
        for i in range(end):
            x=max(0,m5(L,i)-m5(H,i))/mx
            if m[0]=='t': t+=x*x
            else: o+=x*x/4
        if m[0]=='t': lt+=sum(L[:end]); ht+=sum(H[:end])
        else: lo+=sum(L[:end]); ho+=sum(H[:end])
    rt=ro=cs=0.0; k=R.mult(f['level'])/R.mult(24)
    for a,b,e,dealt,dead in f['life'].values():
        if e not in R.SEED: continue
        s=max(0,min(end,b)-max(0,a)); rt+=s*R.SEED[e][0]*k; ro+=s*R.SEED[e][1]*k; cs+=s
    return dict(end=end,o=o,t=t,lo=lo,lt=lt,ho=ho,ht=ht,rt=rt,ro=ro,cs=cs)
if __name__=='__main__':
    base,tree=R.libs(); base.cut_at.argtypes=[D]
    G=C.defaultdict(list)
    for f in R.F:
        if f['src']=='ref' or not R.judged(f): continue
        m=meas(f); base.cut_at(1e9); p,o=R.project(base,f); base.cut_at(float(m['end'])); q,oc=R.project(base,f)
        G[f['spec'],f['src'],f['level']].append((f,m,p,q,o,oc))
    print('group | n died(tank) | expected full, cut | measured/projected hazard sums others, tank (cut) | deaths per measured unit others,tank | others lost/rows, tank lost/rows | fought/proj kill')
    for k,v in sorted(G.items()):
        dd=[x[0]['deaths'][0][1]=='t' for x in v if x[0]['deaths']]
        S=lambda k:sum(x[1][k] for x in v)
        print(*k,'|',len(v),len(dd),sum(dd),'| %.1f %.1f'%(sum(x[2] for x in v),sum(x[3] for x in v)),'| oth meas %.2f proj %.2f = %.2f ; tank %.2f %.2f = %.2f'%(S('o'),sum(x[5][1] for x in v)/12,S('o')/(sum(x[5][1] for x in v)/12),S('t'),sum(x[5][0] for x in v)/1.6,S('t')/(sum(x[5][0] for x in v)/1.6)),
          '| %.1f %.1f'%((len(dd)-sum(dd))/S('o'),sum(dd)/S('t')),'| %.2f %.2f'%(S('lo')/S('ro'),S('lt')/S('rt')),'| %.2f'%(sum(x[0]['o']['fight_s'] for x in v if x[0]['o']['outcome']=='kill')/max(1,sum(x[4][2] for x in v if x[0]['o']['outcome']=='kill'))))
