"""why.py RUN REASON-REGEX [level] - the low seconds under one refusal of `pull.leftover`: which creatures live, the chain state, the pace; the longest stays listed"""
import sys,re; from lib import *
P=load(sys.argv[1]); rx=re.compile(sys.argv[2]); L=int(sys.argv[3]) if len(sys.argv)>3 else 24
E=C.Counter(); CH=C.Counter(); st_=[]
for s,p in P.items():
    if p['level']!=L: continue
    G=grid(p); ev=sorted([(t,k,d) for t,_,k,d in p['rows'] if k in('pull.leftover','pull.chain','pull.stand')],key=lambda x:x[0]); i=0; why='';ch='';cur=None;tn=-99
    for x in G['act']:
        while i<len(ev) and ev[i][0]<=x+1:
            t,k,d=ev[i]; i+=1
            if k=='pull.leftover': why=d['result']+' '+d.get('why','')
            elif k=='pull.chain': ch=d.get('result')
        n=len(G['A'][x])
        if 0<n<=3 and rx.search(why):
            e=tuple(sorted(p['entry'].get(u) for u in G['A'][x])); E[e]+=1; CH[ch]+=1
            if cur and x-cur[2]<=2: cur[2]=x
            else:
                if cur: st_.append(cur)
                cur=[s,x,x,why,ch,e]
    if cur: st_.append(cur)
print(sum(E.values()),E.most_common(14),CH.most_common(8))
for q in sorted(st_,key=lambda q:q[1]-q[2])[:14]: print(q)
