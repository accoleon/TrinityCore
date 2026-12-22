"""hp.py r4|r5 party from to: each second hp% of the members (damage.taken hp), damage taken by source, damage lost5s"""
import sys
from lib import *
r,s,a,b=sys.argv[1],sys.argv[2],float(sys.argv[3]),float(sys.argv[4])
c=connect('../%s.sqlite'%r);R=2 if r=='r5' else 3;n,K=keys(c,R);t0,lv,inst=K[s]
M={g:SP[x[:4]] for g,x in n.items() if x[-2:]==s and x[:4] in SP};q=','.join(map(str,M))
H={};mx={};L=C.defaultdict(C.Counter);src=C.defaultdict(C.Counter);out=C.defaultdict(list)
dead={}
for t,g,f,ty,p in c.execute(f"select t,guid,feature,type,payload from event where run_id=? and t between ? and ? and guid in ({q}) and ((feature='damage' and type='taken') or feature in('death','cooldown') or (feature='heal' and type='done')) order by t,id",(R,t0+a*1000,t0+b*1000)):
    d=J(p);i=int((t-t0)/1000)
    if ty=='taken':
        if d.get('max_hp'):
            mx[g]=d['max_hp'];h=max(0,d['hp']-d.get('health_removed',0));out[i].append(('h',g,100*h/mx[g]))
            v=100*d.get('health_removed',0)/mx[g]
            L[i][g]+=v
            if v>8:src[i][(M[g],d['source'][:14],d['spell'])]+=v
    elif ty=='died':out[i].append(('DIED',g,0))
    elif ty=='revived':out[i].append(('REV',g,0))
    elif f=='cooldown' and ty=='cast':out[i].append(('cd',g,d['spell']))
cur={g:100 for g in M};O=sorted(M,key=lambda g:'Brew Resto Feral Arms Outlaw'.split().index(M[g]))
print('t    '+' '.join('%5s'%M[g][:5] for g in O)+'  lost5')
for i in range(int(a),int(b)+1):
    ex=[]
    for k,g,v in out[i]:
        if k=='h':cur[g]=v
        elif k=='cd':ex.append('%s:%d'%(M[g],v))
        else:ex.append(k+' '+M[g]);cur[g]=0 if k=='DIED' else 50
    l=sum(L[j][g] for j in range(i-4,i+1) for g in M)
    print('%4d '%i+' '.join('%5.0f'%cur[g] for g in O)+' %5.0f '%l,' '.join(ex),'|',', '.join('%s<%s/%d %.0f'%(*k,v) for k,v in src[i].most_common(5)))
