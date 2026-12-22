from a5 import *
def cat(R,lab):
    C=collections.Counter()
    for x in R:
        s=x['since']; C['barrier on' if x['up'] else 'use running, none on the member' if s<=20 else 'cooldown (20-100 s after a use)' if s<100 else 'late cooldown 100-120' if s<120 else 'ready' if s<900 else 'not used yet']+=1
    n=len(R); print(lab,n,{k:f'{v} ({v/n:.0%})' for k,v in C.most_common()})
A=[]; 
for k in (25,24,23): a=list(ref_rows(k)); cat(a,f'log +{k}'); A+=a
cat(A,'logs 23-25')
O=[]
for n in P24+P20:
    a=list(our_rows(n)); cat(a,n); O+=a
cat([x for x in O if x['k'][0]=='u'],'ours +24'); cat([x for x in O if x['k'][0]=='t'],'ours +20')
print('member not covered in a running use:'); 
for x in O:
    if not x['up'] and x['since']<=20: print(x['k'],x['spec'],round(x['t']),round(x['since'],1),'shields',round(x['abs']/x['mx'],2))
print('refs:'); 
for x in A:
    if not x['up'] and x['since']<=20: print(x['k'],x['spec'],round(x['t']),round(x['since'],1),'shields',round(x['abs']/x['mx'],2))
