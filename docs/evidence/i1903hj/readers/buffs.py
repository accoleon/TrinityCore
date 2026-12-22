"""buffs.py PKL SPEC : per own buff the share of 0-31 s (the reference's cached span) and first application, all sides"""
import sys,pickle,collections as Co,subprocess
from lib import mpc
S=pickle.load(open(sys.argv[1],'rb')); spec=sys.argv[2]; hi=float(sys.argv[3]) if len(sys.argv)>3 else 31; N=dict(S['ref']['names'])
T=Co.defaultdict(dict)
for side,s in S.items():
    g=[k for k,v in s['who'].items() if v==spec][0]; on={}; first={}; tot=Co.Counter(); ns=Co.Counter()
    for t,p,w,sp,st,mx,own in sorted(s['A'],key=lambda x:x[0]):
        if p!=g or t>hi: continue
        if w in('applybuff','apply','refreshbuff','applybuffstack','refresh','stack','update') and sp not in on: on[sp]=t
        if w in('applybuff','apply','refreshbuff','refresh','applybuffstack'): ns[sp]+=t>=0
        if w in('removebuff','remove'):
            a=on.pop(sp,-99); tot[sp]+=max(0,t-max(a,0)); 
    for sp,a in on.items(): tot[sp]+=hi-max(a,0)
    for sp in set(tot)|set(ns): T[sp][side]=(tot[sp]/hi,ns[sp])
sides=[x for x in S if x!='ref' ]
import statistics as st
sp2=[x for x in T]
names=mpc.Spells() if hasattr(mpc,'Spells') else None
for sp in sorted(T,key=lambda x:-T[x].get('ref',(0,0))[0]):
    o=[T[sp].get(x,(0,0)) for x in sides]
    rr=T[sp].get('ref'); mo=st.mean(x[0] for x in o)
    if rr is None and mo<.05: continue
    print('%8d %-32s ref %s  ours %.2f n%.1f  %s'%(sp,N.get(sp) or '?', '%.2f n%d'%rr if rr else '  -    ',mo,st.mean(x[1] for x in o),' '.join('%.1f'%x[0] for x in o)))
