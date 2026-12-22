import sys,glob,pickle,statistics as S,collections as C
sys.path.insert(0,"/home/accoleon/wowmidnight/stacks/active/i1903lr/tree/docs/evidence/i1903la/readers")
import common
P={p.split("/")[-1][:-4]:p for p in glob.glob("work/logs/home/accoleon/wowmidnight-runtime/evidence/i1903la/work/*.pkl")}
import os
def raw(n): return pickle.load(open(P[n],"rb"))
def run(n):
    f=f"work/{n}.run"
    if not os.path.exists(f): pickle.dump(common.log(P[n]),open(f,"wb"))
    return pickle.load(open(f,"rb"))
N=sorted(P)
