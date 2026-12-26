"""window.py JSON...: the counts of bunch.py and of each.py's swings at damage dealers in the two staged windows, the same for every side: first = the first 205 s of the key; snow = from the
first swing of a Frostfang 241874 at the tank to its last within 120 s. Sides: logs, before (whole keys of i1903wa, i1903vx, i1903vn), now (tag wm: rounds wq, wr of d393b2cc743 and wt, wv of 273aeb3918a)."""
import sys,json,collections,statistics as st
from bunch import stats,q
def cut(K,w):
    tk={int(p) for p,(s,r) in K['players'].items() if r=='tank'}
    if w=='first': a,b=0,205
    else:
        f=[h[0] for h in K['hits'] if h[3]==1 and h[1]==241874 and h[4] in tk]
        if not f: return None
        a=f[0]; b=max(x for x in f if x<=a+120)
    H=[h for h in K['hits'] if a<=h[0]<=b]
    if not any(h[3]==1 and h[4] in tk for h in H): return None
    return dict(K,hits=H,died=[d for d in K['died'] if a<=d[0]<=b+5],win=(a,b))
if __name__=='__main__':
    G=collections.defaultdict(list)
    for f in sys.argv[1:]:
        K=json.load(open(f)); side='logs' if K['side']=='log' else ('now, build 2' if K['key'][3] in 'tv' else 'now, build 1') if K['key'].startswith('wm') else 'before'
        for w in ('first','snow'):
            if side.startswith('now') and (K['key'][3] in 'qt')!=(w=='first'): continue
            C=cut(K,w)
            if C: G[w,side].append(C)
    for w in ('first','snow'):
        base=None
        for side in ('logs','before','now, build 1','now, build 2'):
            Ks=G.get((w,side))
            if not Ks: continue
            R=[stats(K) for K in Ks]; A={m:[x for r in R for x in r[m]] for m in R[0]}; N=len(A['n'])
            v=dict(creatures=st.mean(A['n']),most_50ms=st.mean(A['w50']),most_100ms=st.mean(A['w100']),most_250ms=st.mean(A['w250']),pct_sec_5_in_100ms=100*sum(x>=5 for x in A['w100'])/N,
                gaps_1s_a_minute=60*sum(x>=1 for x in A['gap'])/N,share_250ms_mean=st.mean(A['share']),share_250ms_p99=q(A['share'],.99),share_250ms_max=max(A['share']),tank_taken_a_second=st.mean(A['shareall']),swings_creature_second=st.mean(A['rate']))
            dd=0; inst=collections.Counter(); mxs=0
            for K in Ks:
                D={int(p) for p,(s,r) in K['players'].items() if r=='dps'}; e=collections.defaultdict(list)
                for h in K['hits']:
                    if h[3]==1 and h[4] in D: dd+=1; e[h[4]].append(h)
                for x in e.values():
                    for i,h in enumerate(x):
                        n={y[2] for y in x[i:] if y[0]-h[0]<=.1}
                        if len(n)>1: inst[len(n)]+=1; mxs=max(mxs,sum(y[5] for y in x[i:] if y[0]-h[0]<=.1)/(h[8] or 1e9))
            v['swings_at_dealers_a_play']=dd/len(Ks)
            if side=='logs': base=v
            print(f"\n{w} {side}: plays {len(Ks)} seconds {N}; two or more creatures at one dealer within 100 ms {dict(inst)}, largest share {mxs:.2f}; deaths {sum(len(K['died']) for K in Ks)} in {sum(bool(K['died']) for K in Ks)} plays")
            print('  '+' | '.join(f"{k} {x:.3f}"+(f" ({x/base[k]:.2f})" if side!='logs' and base and base[k] else '') for k,x in v.items()))
