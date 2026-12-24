from common import *
from math import comb
tot={}
for n,rn in SETS+[(LIVE,a) for a in(6,7,8,9)]:
    c=o=0;m=0
    for k in keys(n,rn):
        if not k.snow: continue
        m+=(k.hi-k.snow)/60000
        for t,g,p in k.q("select t,guid,payload from event_row where run_id=? and instance_id=? and feature='rotation' and payload like '%1044,%' and t between ? and ?",rn,k.inst,k.snow,k.hi):
            j=json.loads(p)
            if j.get('spell')==1044 and p and ('hp_from' in j or 'site' in j): c+=1
    print(n[-6:],rn,'%.0f min'%m,'Freedom casts',c,'%.2f/min'%(c/m))
def p(a,ma,b,mb):
    q=ma/(ma+mb); n=a+b; return sum(comb(n,i)*q**i*(1-q)**(n-i) for i in range(a+1))
print('waves 4-6: 19 episodes in 219 min against 45 in 215 (lq9-12): one-sided p %.4f; against 24 in 116 (lq11+lq12): %.4f; wave 3: 16 in 74: %.2f'%(p(19,219,45,215),p(19,219,24,116),p(16,74,45,215)))
print('deaths among them 6 in 219 min against 15 in 215: p %.3f'%p(6,219,15,215))
