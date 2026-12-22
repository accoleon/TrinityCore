"""low.py RUN - every trash second with one to three alive, by what kept the next pull away: the state of `pull.leftover` (a row at each change), a chain that gathers, the boss next, recovery"""
import sys; from lib import *
P=load(sys.argv[1]); dbg=sys.argv[2:] 
K=C.defaultdict(C.Counter); N=C.Counter(); H=C.defaultdict(C.Counter)
for s,p in P.items():
    G=grid(p); lv=p['level']; N[lv]+=1; ev=sorted([(t,k,d) for t,_,k,d in p['rows'] if k in('pull.leftover','pull.chain','pull.pull','pull.stand')],key=lambda x:x[0])
    i=0; left=None; chain=None; hist=[]
    for x in G['act']:
        while i<len(ev) and ev[i][0]<=x+1:
            t,k,d=ev[i]; i+=1
            if k=='pull.leftover': left=(d['result'],d.get('why',''))
            if k=='pull.chain': chain=d.get('result')
        n=len(G['A'][x])
        if not 0<n<=3: continue
        import re
        w=left[1] if left else ''
        w=re.sub(r'\d+:','',w); r=left[0] if left else 'none'
        K[lv][(r,w)]+=1; H[lv][chain]+=1
for lv in K: print(f'+{lv}: {sum(K[lv].values())/N[lv]:.0f} s a party;',', '.join(f'{a} {b} {v/N[lv]:.0f}' for (a,b),v in K[lv].most_common(26))); print('   chain state:',[(a,round(v/N[lv])) for a,v in H[lv].most_common(12)])
