"""rise.py: how strongly a fight worse than the learned drop counts (LearnDrop's DROP_RISE), each half judged with the other half's drops; then +24 gathers with and without a Spirit of Hunger by size: with a death / all."""
from concurrent.futures import ProcessPoolExecutor
import seeds
from model import *
F=ALL(); H2=[seeds.table(F,h)[0] for h in (0,1)]; HA=seeds.table(F)[0]; B=NOW()
def P(T,r): return dict(NEW,drop={e:asym(T[e if e!=245752 else 241816],r) for e in NEW["drop"]})
def go(r):
    res=[]; sp=[]
    for h in (0,1):
        p=P(H2[1-h],r); C=[x for x in CASES if x[0]["half"]==h]; sp.append(round(p["drop"][245855]/1e3)); res.append(score(C,[run(B,c,p) for f,c in C])["all"])
    p=P(HA,r); a=score(CASES,[run(B,c,p) for f,c in CASES])["all"]
    return r,sp,[tuple(x) for x in res],round(p["drop"][245855]/1e3),tuple(a)
if __name__=="__main__":
    print("smallest other pool, k:",[round(x/1e3) for x in q([min(b[2] for b in c["body"] if not b[0]) for f,c in CASES],.05,.25,.5,.75,.95)])
    with ProcessPoolExecutor(8) as ex:
        for r,sp,res,s,a in ex.map(go,(1,2,3,4,5,6,7,8)):
            m=[sum(x) for x in zip(*res)]; print(r,"Spirit",sp,"cross: foreseen %d missed %d fa %d through %d members missed %d"%tuple(m),"| all data Spirit",s,a)
    # by size with a Spirit: how often a death
    for a,b in ((1,1),(2,3),(4,5),(6,7),(8,11),(12,30)):
        x=[bool(f["deaths"]) for f,c in CASES if f["level"]==24 and any(t[1]==245855 for t in c["tg"]) and a<=len(c["tg"])<=b]; y=[bool(f["deaths"]) for f,c in CASES if f["level"]==24 and not any(t[1]==245855 for t in c["tg"]) and a<=len(c["tg"])<=b]
        print(f"+24 {a}-{b}: with a Spirit {sum(x)}/{len(x)}, without {sum(y)}/{len(y)}")
