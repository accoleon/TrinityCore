"""Seconds of gaps over one global cooldown with the target out of reach, a living minute of the clean window, each stand."""
from common import *; from clean import window,causes; import sys
for f in sys.argv[1:]:
    for sp in('Arms','Feral','Outlaw'):
        o=[];L_=0;G=0;A=0
        for s in ours(f):
            w=window(s)
            if not w or w[1]-w[0]<30: continue
            p=[q for q,v in s['who'].items() if v==sp][0]; liv=sum(alive(s,p,q/10) for q in range(int(w[0]*10),int(w[1]*10)))/10
            T,O,L=causes(s,sp); g=sum(r[2] for r in L if 'out of reach: yes' in r[3] or r[3] in('target out of reach','walk to a new target')); a=sum(r[2] for r in L)
            o.append(round(60*g/liv,1)); L_+=liv; G+=g; A+=a
        print(f,sp,'out of reach %.1f s a minute, all gaps %.1f s a minute, stands'%(60*G/L_,60*A/L_),o)
