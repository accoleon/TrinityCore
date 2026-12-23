import json,math,statistics as st
W='/home/accoleon/wowmidnight-runtime/evidence/i1903-tempo/work/j/'
mult=lambda k:1.07**max(min(k,10)-1,0)*1.1**max(k-10,0)
def f(r,end=None):
    o=json.load(open(W+r+'.json')); tk=next(s for s,v in o['members'].items() if v=='tank'); sq=next(u for u in o['units'] if u['entry']==250478)
    a=min(x[0] for x in o['taken'] if x[2]==1309964); print(r,a,sq['first'],sq['death'],end) if L0 else None; b=end or (sq['death'] if sq['death'] and sq['death']<a+60 else None) or max(x[0] for x in o['taken'] if x[2]==1309964 and x[0]<a+60); n=int(b-a); W5=[];tot=0
    # all it deals but the wind: to the members beside the tank
    T=[x for x in o['taken'] if x[3]==250478 and x[2]!=1252825 and a<=x[0]<a+n]
    k=mult(24)/mult(o['level'])
    for m in o['members']:
        if m==tk: continue
        v=[0]*n
        for x in T:
            if x[1]==m: v[int(x[0]-a)]+=x[4]*k
        tot+=sum(v); W5+=[sum(v[i-4:i+1])/5 for i in range(4,n)]
    tank=sum(x[4] for x in T if x[1]==tk)*k
    return r,o['level'],n,tot/n,st.pstdev(W5)/st.mean(W5),tank/n
L0=len(__import__('sys').argv)>1
for L in ('22980036 26019547 26582959 26968381 26976463 27177711 27217303 27263458 27596246 27681167 27700909'.split(),['ac','ad','ba','bc','aa']):
    q=[f(*([x] if isinstance(x,str) else x)) for x in L]
    for x in q: print(x[0],'+%d %d s | others %.0fk a second at +24 | std/mean %.2f | tank lost %.0fk'%(x[1],x[2],x[3]/1e3,x[4],x[5]/1e3))
    S=sum(x[2] for x in q); print('  all: %d s others %.0fk std/mean %.2f tank %.0fk'%(S,sum(x[2]*x[3] for x in q)/S/1e3,sum(x[2]*x[4] for x in q)/S,sum(x[2]*x[5] for x in q)/S/1e3))
