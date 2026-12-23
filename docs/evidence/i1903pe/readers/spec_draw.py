"""spec_draw.py: per spec damage k/s, casts, targets struck by seconds since the newest creature's first hit (8+ living, trash) and by seconds since the gather's first hit."""
import sys, collections as C, math, statistics as st
T="/home/accoleon/wowmidnight-runtime/evidence/i1903-tempo/"
IDS=sys.argv[1:] or "26968381 22980036 27681167 27700909 26019547 26582959 26976463 27177711 27217303 27263458 27596246 aa ab ac ad ba bc".split()
sys.argv=["x",T+"work/j","/dev/null",*IDS]
exec(open(T+"readers/tables.py").read().rsplit("main()",1)[0])
B=[(0,3),(3,6),(6,10),(10,15),(15,20),(20,30)]
def run(i):
    d=load(i); real=[u for u in d["units"] if u["real"] and not u["touch"] and u["death"]]; keys={u["key"] for u in real}
    dm=C.defaultdict(C.Counter); tg=C.defaultdict(lambda:C.defaultdict(set)); cs=C.defaultdict(C.Counter)
    for t,s,sp,en,k,a in d["done"]: dm[s][int(t)]+=a; tg[s][int(t)].add(k)
    for t,s,sp in d["casts"]: cs[s][int(t)]+=1
    out=C.defaultdict(C.Counter); n=C.Counter(); gs=[]
    for s in range(int(d["end"])):
        if any(b[0]<=s<=(b[1] or 0) for b in d["boss"].values()): continue
        L=[u for u in real if u["start"]<=s<u["death"]]
        if len(L)<8: continue
        a=s-max(u["start"] for u in L); k=next((j for j,(x,y) in enumerate(B) if x<=a<y),None)
        if k is None: continue
        n[k]+=1
        for m in d["members"]: out[m][k]+=dm[m][s]; out[m,"t"][k]+=len(tg[m][s]); out[m,"c"][k]+=cs[m][s]
        out["living"][k]+=len(L)
    g=[]
    for us in gathers(d):
        a,b=us[0]["start"],us[-1]["start"]; al=[u for u in real if u["start"]<=b and u["death"]>b]
        if len(al)<8 or any(x[0]<=a<=(x[1] or 0) for x in d["boss"].values()): continue
        cur=[]
        for q in range(0,30): cur.append((len([u for u in real if u["start"]<=a+q<u["death"]]),{m:sum(dm[m][int(a)+q+z] for z in (0,)) for m in d["members"]}))
        g.append((a,b,len(us),len(al),cur))
    return d,n,out,g
if __name__=="__main__":
    print("run | spec | k/s, targets struck a second, casts a second at "+" / ".join(f"{x}-{y}" for x,y in B)+" s after the newest first hit (8+ living)")
    pool=C.defaultdict(lambda:C.defaultdict(list))
    for i in IDS:
        d,n,o,g=run(i)
        print(i,"seconds"," / ".join(str(n[k]) for k in range(len(B))),"living"," / ".join(f"{o['living'][k]/max(1,n[k]):.1f}" for k in range(len(B))))
        for m in d["members"]: print("  ",f"{m:14}"," / ".join(f"{o[m][k]/max(1,n[k])/1e3:5.0f} {o[m,'t'][k]/max(1,n[k]):4.1f} {o[m,'c'][k]/max(1,n[k]):.2f}" for k in range(len(B))))
    print("\ngathers with 8 or more living at the last first hit: from-to (new, living); party M/s in 5 s steps from the first hit; living at those")
    for i in IDS:
        d,n,o,g=run(i)
        for a,b,x,l,c in g: print(i,f"{a:.0f}-{b:.0f} ({x},{l})"," ".join(f"{sum(sum(q[1].values()) for q in c[j:j+5])/5e6:.1f}@{c[min(j+4,29)][0]}" for j in range(0,30,5)))
