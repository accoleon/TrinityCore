"""calib.py: the chance of a first death over the creatures met against what happened, by the number of Spirits of Hunger met, by level, first gathers apart."""
from lib import *
N=NOW()
def q3(f): return sum(1 for h,e,a in met(f) if e==SPIRIT)
if __name__=='__main__':
    R=[]
    for f in F:
        if not met(f) or f['d']['chain'] not in (12,21,11): continue
        e=died(f); lim=f['o']['fight_s']
        # overlapped gathers are cut off: their chance only counts to the end recorded
        R.append((chance(N,f),e is not None,q3(f),f['level'],f['d']['seq']==1,f))
    print(len(R),'gathers')
    def row(lab,g): print(f"{lab:34} n {len(g):3} deaths {sum(x[1] for x in g):3} expected {sum(x[0] for x in g):5.1f}")
    for k in (0,1,2,3): row(f'spirits {k}{"+" if k==3 else ""}',[x for x in R if (x[2]==k if k<3 else x[2]>=3)])
    for lv in (20,24):
        for k in (0,1,2): row(f'+{lv} spirits {k}{"+" if k==2 else ""}',[x for x in R if x[3]==lv and (x[2]==k if k<2 else x[2]>=2)])
    row('first gathers',[x for x in R if x[4]]); row('later gathers',[x for x in R if not x[4]])
    row('later, 2+ spirits',[x for x in R if not x[4] and x[2]>=2])
    for lo,hi in ((0,.1),(.1,.2),(.2,.3),(.3,.4),(.4,2)): row(f'chance {lo}-{hi}',[x for x in R if lo<=x[0]<hi]); row(f'   later 2+ spirits',[x for x in R if lo<=x[0]<hi and x[2]>=2 and not x[4]])
