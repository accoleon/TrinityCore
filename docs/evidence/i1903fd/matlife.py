"""Life of a Matriarch with Mother's Wrath: swings by step per minute of tank fight and stacked seconds. Ours: from the size of its swings."""
from norm import *
def f(L,base,key):
    segs=0;sec=0;nt=0;ns=0;lives=[];pk=collections.Counter()
    for r in L:
        by=collections.defaultdict(list)
        for h in r['hits']:
            if h['src']=='Territorial Matriarch' and h['sp']==0 and h['net']>0: by[h['key']].append((h['t'],round((h[key]/base-1)*2)))
        for k,v in by.items():
            v=[(t,max(0,min(10,s))) for t,s in v]; nt+=1; s=[t for t,x in v if x>=1]
            pk[max(x for t,x in v)]+=1
            if s: ns+=1; lives.append(max(t for t,x in v)-s[0])
    print(nt,'Matriarchs, stacked',ns,'peak steps',sorted(pk.items()),'seconds from first stacked to last swing: median',st.median(lives) if lives else 0,'p75',st.quantiles(lives,n=4)[2] if len(lives)>2 else 0,'max',max(lives or [0]))
for c,n in REFS: f([ref(c)],1809e3,'un')
for s in('dd','df','dg','dn','dj'): print(s,end=' '); f(load([s]),1040e3,'net')
