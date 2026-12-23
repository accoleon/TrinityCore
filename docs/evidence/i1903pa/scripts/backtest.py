"""backtest.py GUIDE: the burn models against the recorded gathers of aa, ab, ad that ended before the next began."""
import sys
exec(open("project.py").read().split("res={}")[0])
def rateof(k,r): return r[0] if k<4 else r[1] if k<8 else r[2] if k<12 else r[3]
def seq(spawns,rate,big=True):
    """the damage falls on every living creature in the share of its health but the smallest die first: a stage a creature"""
    h=sorted((HP[int(SP[s]["id"])]/1.1**4 for s in spawns)); return sum(x*1000/rateof(len(h)-i,rate) for i,x in enumerate(h))
def flat(spawns,rate):
    h=[HP[int(SP[s]["id"])]/1.1**4 for s in spawns]; n=len(h); return sum(sum(h)/n*1000/rateof(k,rate) for k in range(1,n+1))
obs={"aa":[("1 2 3 4 5",83),("6 7",63),("10 11 12 13 14 15",73),("30 31",88),("35 32",66),("33",67)],"ab":[("1 2 3 4 5",77),("6 7",63),("10 11 12 13 14 15",80),("30 31",84),("35",56),("28",77)],
     "ad":[("1 2 3 4 5",71),("6 7",77),("10 11 12 13 14 15",74),("30 31",86),("35 32",98),("33",65)]}
if __name__=="__main__":
    import statistics as st
    er={"equal":[],"seq":[],"flat":[]}
    for k,l in obs.items():
        for ps,sec in l:
            sp=[s for p in ps.split() for s in P[p]]; v={"equal":burn(sp,KEY[k][0]),"seq":seq(sp,KEY[k][0]),"flat":flat(sp,KEY[k][0])}
            for m in v: er[m].append(v[m]/sec)
            print(k,ps,"| recorded",sec,"|"," ".join(f"{m} {x:.0f}" for m,x in v.items()))
    for m,x in er.items(): print(m,"median ratio %.2f, spread %.2f"%(st.median(x),st.pstdev(x)))
