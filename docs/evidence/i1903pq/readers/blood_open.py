"""Blood: damage k/s and casts a minute by ability in 0-6 s after the newest first hit (8+ living, trash), logs against ours; and whom each unit was struck by first."""
import sys, collections as C, statistics as st
T="/home/accoleon/wowmidnight-runtime/evidence/i1903-tempo/"
IDS="26968381 22980036 aa ab ac ad ba bb bc bd".split()
sys.argv=["x",T+"work/j","/dev/null",*IDS]
exec(open(T+"readers/tables.py").read().rsplit("main()",1)[0])
NM={str(k):v for k,v in AB.items()}
def nm(s): return f"{NM.get(str(s),s)}:{s}"
def secs(d,lo,hi):
    real=[u for u in d["units"] if u["real"] and not u["touch"] and u["death"]]; out=set()
    for s in range(int(d["end"])):
        if any(b[0]<=s<=(b[1] or 0) for b in d["boss"].values()): continue
        L=[u for u in real if u["start"]<=s<u["death"]]
        if len(L)>=8 and lo<=s-max(u["start"] for u in L)<hi: out.add(s)
    return out
if __name__=="__main__":
    for lo,hi in((0,3),(3,6),(6,15)):
        print(f"== {lo}-{hi} s: ability, k/s (hits/s) in log 26968381, 22980036, median of ours; casts a minute")
        R={}
        for i in IDS:
            d=load(i); t=d["tank"]; S=secs(d,lo,hi); n=max(1,len(S)); dm=C.Counter(); h=C.Counter(); cs=C.Counter()
            for x in d["done"]:
                if x[1]==t and int(x[0]) in S: dm[x[2]]+=x[5]/1e3/n; h[x[2]]+=1/n
            for x in d["casts"]:
                if x[1]==t and int(x[0]) in S: cs[x[2]]+=60/n
            R[i]=(n,dm,h,cs)
        ab=C.Counter()
        for i in IDS: ab.update(R[i][1])
        own=IDS[2:]
        print("seconds",[R[i][0] for i in IDS],"k/s",[round(sum(R[i][1].values())) for i in IDS])
        for a,_ in ab.most_common(22): print(f"{nm(a):38} "+"  ".join(f"{R[i][1][a]:5.0f} ({R[i][2][a]:.1f})" for i in IDS[:2])+f" | {st.median(R[i][1][a] for i in own):5.0f} ({st.median(R[i][2][a] for i in own):.1f})")
        ca=C.Counter()
        for i in IDS: ca.update(R[i][3])
        print("casts/min"); 
        for a,_ in ca.most_common(26): print(f"{nm(a):38} "+"  ".join(f"{R[i][3][a]:5.1f}" for i in IDS[:2])+f" | {st.median(R[i][3][a] for i in own):5.1f}")
