import sys; sys.path.insert(0,'/tmp/gu')
from lib import *
F=[r for r in pickle.load(open('/tmp/gu/refs.pkl','rb')) if r['e']==241814]; O={(r['p'],r['g']):r for r in pickle.load(open('/tmp/gu/dist.pkl','rb'))}
def rep(tag,L):
    for far in(0,1):
        z=sorted(a for a,d in L if (d>12)==bool(far)); print(tag,'far' if far else 'near',len(z),'kick after cast start: p25 %.2f median %.2f p75 %.2f'%tuple(z[int(len(z)*q)] for q in(.25,.5,.75)))
L=[]
for r in F:
    B=[t for t,y,a in r['casts'] if y=='begincast']
    for t,*_ in r['ints']:
        b=[x for x in B if 0<=t-x<2.7]; s=int(t-r['first'])
        if b and 0<=s<len(r['ser']) and r['ser'][s]: L.append((t-b[-1],r['ser'][s][0]))
rep('refs',L); L=[]
for n in PARTIES:
    o=load(n)
    for t,g,p in o.kick:
        if p['result']!='interrupted' or p['victim_entry']!=241814: continue
        r=next((r for k,r in O.items() if k[0]==n and int(k[1].rsplit('-',1)[1],16)==p['victim_guid']),None); B=[x for x,b,_ in o.casts[(241814,p['victim_guid'])] if b]
        b=[x for x in B if 0<=t-x<2.7]; s=int(t-r['first']) if r else -1
        if b and r and 0<=s<len(r['ser']) and r['ser'][s]: L.append((t-b[-1],r['ser'][s][0]))
rep('ours',L)
