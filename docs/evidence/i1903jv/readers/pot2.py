import pot,sys,collections,statistics as st
from concurrent.futures import ProcessPoolExecutor
def main():
    N=[('now','base.dsl','old',''),('die','base.dsl','old','a36'),('die','v_hw60.dsl','boss',''),('die','v_hw60.dsl','boss','a36'),('die','v_vig2h3.dsl','boss','a36'),('die','v_vig2h3.dsl','old','a36'),('die','v_hurt3_hw60.dsl','boss','a36')]
    with ProcessPoolExecutor(4) as ex: R=list(ex.map(pot.job,N))
    b=R[0]
    for n,o in zip(N,R):
        de=[x for x in o if x[2]]; w=sum(1 for x,y in zip(b,o) if x[2] and not y[2]); l=sum(1 for x,y in zip(b,o) if y[2] and not x[2])
        print(f"{' '.join(n):34} dies {len(de)}/{len(o)} saved {w} lost {l} |",dict(collections.Counter(x[2][0] for x in de)),'| by cycle',[sum(1 for x in de if 40*k<=x[2][1]+20<40*k+40) for k in range(8)],'| mean lowest of the runs with no death',round(st.mean([x[3] for x in o if not x[2]]),1))
if __name__=='__main__': main()
