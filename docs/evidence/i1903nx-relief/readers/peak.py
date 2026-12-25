"""The best ten seconds of the party's damage in the second gather, ours beside the own log. Ours: from 15 s before the second gather stands to second 260; the log: its second gather
(gathertime.py's seconds). python3 peak.py <archive> <run> [...]"""
import sys,pickle,statistics as st
sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903nr/tree/docs/evidence/i1903nr-relief/readers')
from common import *
W={'24953478':(89,170),'24460440':(129,191),'23320902':(119,190),'23351536':(97,175),'27677950':(73,144)}
refs={str(r['run']):r for r in pickle.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903nm-spirit/work/refs.pkl','rb'))}
def best(ev):
    ev=sorted(ev); b=(0,0); j=0; s=0
    for i,(t,a) in enumerate(ev):
        s+=a
        while ev[j][0]<t-10: s-=ev[j][1]; j+=1
        b=max(b,(s,ev[j][0]))
    return b
for f,run in zip(sys.argv[1::2],sys.argv[2::2]):
    c=open_db(f); R=collections.defaultdict(list); print('##',f)
    for n,i,s,rt,M in keys(c,int(run)):
        r=rt[4:]
        if r not in W: continue
        ms=','.join(map(str,M)); G=[t for t, in c.execute("select t from event_row where run_id=? and type='chain' and payload like '%%\"result\":\"gathered\"%%' and guid in (%s) and t<? order by t"%ms,(int(run),s+255000))]
        if len(G)<2: R[r].append((n,None,0)); continue
        x=best([((t-s)/1000,a) for t,a in c.execute("select t,amount from damage_done where run_id=? and guid in (%s) and t between ? and ?"%ms,(int(run),G[1]-15000,s+260000))])
        R[r].append((n,x[0]/10,x[1]))
    for r,v in R.items():
        L=best([(e[0],e[1]) for u in refs[r]['U'].values() for e in u['ev'] if W[r][0]<=e[0]<=W[r][1]]); l=L[0]/10; ok=[x[1]/l for x in v if x[1]]
        print(r,'log %.1fM/s at %.0f s |'%(l/1e6,L[1]),' '.join('%s %.1f at %.0f = %.2f'%(n,p/1e6,t,p/l) if p else n+' none' for n,p,t in v),'| median %.2f, keys at 0.8: %d of %d'%(st.median(ok) if ok else 0,sum(x>=.8 for x in ok),len(v)))
