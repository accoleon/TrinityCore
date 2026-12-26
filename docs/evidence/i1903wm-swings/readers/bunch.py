"""bunch.py JSON...: seconds in which five or more creatures fight the tank (each swung at it within 3 s before or after): the most swings within 50, 100 and 250 ms, the longest time without a swing,
the largest share of the tank's health taken in 250 ms; the interval between a creature's swings; swings at damage dealers in the first 5 s of a gather."""
import sys,json,bisect,collections,statistics as st
q=lambda v,p: sorted(v)[int(p*(len(v)-1))] if v else float('nan')
def load(fs): return [json.load(open(f)) for f in fs]
def spans(K):
    """[(begin, end)] seconds with at least 5 creatures on the tank"""
    tk={int(p) for p,(s,r) in K['players'].items() if r=='tank'}
    sw=[(h[0],h[2]) for h in K['hits'] if h[3]==1 and h[4] in tk]; ts=[x[0] for x in sw]; out=[]
    for s in range(int(ts[0]),int(ts[-1])+1):
        a,b=bisect.bisect_left(ts,s-2.5),bisect.bisect_left(ts,s+3.5)
        n=len({x[1] for x in sw[a:b]})
        if n>=5: out.append((s,n))
    return sw,out,tk
def stats(K):
    sw,sec,tk=spans(K); ts=[x[0] for x in sw]; S={s for s,_ in sec}; r=dict(n=[],w50=[],w100=[],w250=[],share=[],gap=[],rate=[],k=[],shareall=[])
    al=[(h[0],h[5],h[8]) for h in K['hits'] if h[4] in tk]; at=[x[0] for x in al]; mx=st.median([h[8] for h in K['hits'] if h[4] in tk and h[8]])
    for s,n in sec:
        i=bisect.bisect_left(ts,s); j=bisect.bisect_left(ts,s+1); r['n'].append(n); r['rate'].append((j-i)/n)
        for w,nm in ((.05,'w50'),(.1,'w100'),(.25,'w250')): r[nm].append(max([bisect.bisect_right(ts,ts[x]+w)-x for x in range(i,j)],default=0))
        i=bisect.bisect_left(at,s); j=bisect.bisect_left(at,s+1)
        r['share'].append(max([sum(a[1] for a in al[x:bisect.bisect_right(at,at[x]+.25)])/mx for x in range(i,j)],default=0))
        r['shareall'].append(sum(a[1] for a in al[i:j])/mx)
    for a,b in zip(ts,ts[1:]):
        if int(a) in S and int(b) in S and b-a<8: r['gap'].append(b-a)
    return r
if __name__=='__main__':
    G=collections.defaultdict(list)
    for K in load(sys.argv[1:]): G['logs' if K['side']=='log' else K['key'][:2]].append((K,stats(K)))
    G['ours']=[x for k,v in list(G.items()) if k!='logs' for x in v]
    for k,v in G.items():
        A={m:[y for _,r in v for y in r[m]] for m in v[0][1]}; N=len(A['n'])
        print(f"{k}: keys {len(v)} seconds {N} creatures {st.mean(A['n']):.1f} swings a creature and second {st.mean(A['rate']):.3f}")
        for m in ('w50','w100','w250'): print(f"   {m}: mean {st.mean(A[m]):.2f} p90 {q(A[m],.9)} p99 {q(A[m],.99)} max {max(A[m])} | seconds with >=5 {100*sum(x>=5 for x in A[m])/N:.2f} % >=7 {100*sum(x>=7 for x in A[m])/N:.2f} % >=9 {100*sum(x>=9 for x in A[m])/N:.2f} %; per creature {sum(A[m])/sum(A['n']):.3f}")
        print(f"   gap: p90 {q(A['gap'],.9):.2f} p99 {q(A['gap'],.99):.2f} max {max(A['gap']):.2f} | gaps of 1 s and more a minute {60*sum(x>=1 for x in A['gap'])/N:.2f}")
        print(f"   share of health in 250 ms: median {st.median(A['share']):.3f} p90 {q(A['share'],.9):.2f} p99 {q(A['share'],.99):.2f} max {max(A['share']):.2f} | >=0.5 {100*sum(x>=.5 for x in A['share'])/N:.2f} % | taken a second {st.mean(A['shareall']):.3f}")
