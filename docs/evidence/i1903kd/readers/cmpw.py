"""cmpw.py A.pkl B.pkl: Nanea fights of two waves: plain (no crit) hit size and hits a minute per class and ability, attack speed, consumables, the feature counts"""
import pickle,sys,statistics as st,collections as C
Z=[]
for f in sys.argv[1:3]:
    H=C.defaultdict(list); N=C.Counter(); S=0; O=pickle.load(open(f,'rb')); K=C.Counter(); cr=C.defaultdict(list)
    for p,v in O.items():
        L=v['b']-v['a']; S+=L
        for t,m,ft,ty,d,x,y in v['rows']:
            if ft=='damage' and ty in('done','white') and 0<=t<=L and d.get('target_entry')==244889:
                k=(m,d.get('spell',0) if ty=='done' else 'white'); N[k]+=1; cr[k].append(bool(d.get('crit')))
                if not d.get('crit') and d.get('amount'): H[k].append(d['amount']/1e3)
            if ft=='consumable': K[m,ty,round(t/20)*20]+=1
    Z.append((H,N,S,K,cr))
a,b=Z
for k in sorted(a[1],key=lambda k:(k[0],-sum(a[0][k] or [0])))  :
    if len(a[0][k])<15 or len(b[0][k])<8: continue
    print(k,f"plain hit {st.median(a[0][k]):.1f} -> {st.median(b[0][k]):.1f} ({st.median(b[0][k])/st.median(a[0][k]):.2f}); a minute {60*a[1][k]/a[2]:.1f} -> {60*b[1][k]/b[2]:.1f}; crit {st.mean(a[4][k]):.2f} -> {st.mean(b[4][k]):.2f}")
