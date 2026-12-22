from norm import *
for c,n in REFS:
    r=ref(c); L=[h for h in r['hits'] if h['src']=='Territorial Matriarch' and h['sp']==0 and h['net']>0]
    print(n,len(L),'unmitigated',collections.Counter(round(h['un']/1809e3*2)/2 for h in L), [x for x in r['N'].items() if x[1] and 'Wrath' in x[1]])
for s in('dd','df','dg','dj'):
    c=collections.Counter()
    for r in load([s]):
        for h in r['hits']:
            if h['src']=='Territorial Matriarch' and h['sp']==0 and h['net']>0: c[round(h['net']/1040e3*2)/2]+=1
    print(s,sorted(c.items()))
