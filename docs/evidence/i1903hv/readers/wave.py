# the wave of the fixed build: first pull of The Hoardmonger per party: result, deaths, haste, Rallying Cry and its driver, cover per bellow
from common import *
SV={97462:'Rally',98008:'SLT',108280:'HTT'}
for P in parties():
    if P['lv']!=24: continue
    H=[e for e in P['enc'] if 'Hoard' in e[0]]
    if not H: print(P['s'],ARM[P['s']],'no boss pull'); continue
    n,T,E,res,i=H[0]; E=E if res else P['end']
    ev=[(t-T,g,k,J(p)) for t,g,k,p,x,y in P['ev'] if T-30<=t<=E+3]
    b=[]
    for t,g,k,d in ev:
        if k=='damage.taken' and d.get('spell') in (1235125,1234681) and (not b or t-b[-1]>15): b.append(t)
    raid=[(t,SV[d['spell']]) for t,g,k,d in ev if k in('cooldown.cast','rotation.cast_unverified') and d.get('spell') in SV]
    cov=['/'.join(n for t,n in raid if x-9<=t<=x+3) or '-' for x in b]
    died=[(round(t),P['M'][g]) for t,g,k,d in ev if k=='death.died']
    orders=[(round(t),d['driver']) for t,g,k,d in ev if k=='controller.order' and d.get('spell')==97462 and d.get('state')=='issued']
    kills=[t for t,g,k,p,x,y in P['ev'] if k=='pull.kill' and t<T]
    lust=[(round(t),d['result'],d.get('boss')) for t,g,k,d in ev if k=='controller.lust_schedule' and d['result']!='not_ready']
    carry=[J(p) for t,g,k,p,x,y in P['ev'] if k=='pull.carry' and t<T]
    print(P['s'],ARM[P['s']],res,round(E-T),'s | pull at',round(T),'| last creature died',round(T-kills[-1]) if kills else None,'s before | carry rows',C.Counter(d.get('result') or d.get('what') or d.get('state') for d in carry).most_common(4))
    print('   bellows',[round(x) for x in b],'cover',cov); print('   deaths',died); print('   Rallying Cry orders',orders,'casts',[round(t) for t,n in raid if n=='Rally']); print('   Bloodlust decisions, haste ready',lust[:4])
