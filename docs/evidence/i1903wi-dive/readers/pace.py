"""pace.py FILE.sqlite...: did the server keep up: casts a member and second, damage of the party a second (M) and the gap between two hits of a Razor Dive (1.00 s in the logs), by ten seconds of the key; the steps of the second gather (median)."""
from hunger import *
from lows import nm
for p in sys.argv[1:]:
    L=keys(p);print(f"== {p} ({len(L)})")
    for name,f in (('casts/member/s',lambda K,a:sum(1 for t,g,ft,ty,d in K['ev'] if ft=='rotation' and ty=='cast_verified' and a<=t<a+10)/50),('damage M/s',lambda K,a:sum(x[5] for x in K['dealt'] if a<=x[0]<a+10)/1e7)):
        print('  ',name,' '.join(f"{sum(f(K,a) for K in L)/len(L):.2f}" for a in range(10,200,10)))
    gaps=C.defaultdict(list)
    for K in L:
        last={}
        for x in K['taken']:
            if nm(K,x[4])=='Razor Dive':
                k=(x[1],x[2]);
                if k in last and x[0]-last[k]<2.5: gaps[int(x[0]//10)*10].append(x[0]-last[k])
                last[k]=x[0]
    print('   Dive gap p90',' '.join(f"{a}:{q(gaps[a],.9):.2f}" for a in range(20,200,10) if gaps[a]))
    R=C.defaultdict(list)
    for K in L:
        s=0
        for t,g,ft,ty,d in K['ev']:
            if ft=='pull' and ty=='pull' and d.get('result')=='cleared' and d.get('pull_n')==1: R['cleared 1'].append(t)
            if ft=='pull' and ty=='chain' and d.get('chain')==16100 and d.get('result') in('begin','to_place','stand','gathered'): R[d['result']].append(t)
            if ft=='pull' and ty=='chain' and d.get('chain')==16100 and d.get('result')=='draw': R['draw '+str(d.get('spawn_id'))[-3:]].append(t)
    print('  ',{k:(len(v),round(q(v))) for k,v in R.items()})
