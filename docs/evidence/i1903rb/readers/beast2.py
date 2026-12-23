"""beast2.py: Beasttamer places in the Nalorakk fight against the boss and the tank (caster places of their casts), per 20 s; damage dealers' targets while they live"""
from lib import *
import math, statistics as st
for s,k in (('qr','aa'),('qr','ac'),('qr','ad'),('qr','ba'),('qf','aa'),('qf','ab')):
    P=load(s,k); nm,a,b,res,h,i=[x for x in P['enc'] if x[0]=='Nalorakk'][0]
    tank=next(g for g,m in P['mem'].items() if m=='Blood'); tp=[(e[0]-a,e[5],e[6]) for e in P['ev'] if e[1]==tank and e[5] is not None and a-40<e[0]<a+130]
    bp=C.defaultdict(list); bo=[]
    for e in P['ev']:
        d=e[4]
        if a-40<e[0]<a+130 and d.get('caster_x'):
            if d.get('caster_entry')==245145: bp[d['caster_guid']].append((e[0]-a,d['caster_x'],d['caster_y'],d['spell']))
            if d.get('caster_entry')==246404: bo.append((e[0]-a,d['caster_x'],d['caster_y']))
    near=lambda L,t: min(L,key=lambda x:abs(x[0]-t)) if L else None
    print(s,k,P['lv'],'boss casts',[(round(x[0]),round(x[1]),round(x[2])) for x in bo][:14])
    for g,v in bp.items():
        out=[];last=None
        for t,x,y,sp in v:
            if last is not None and t-last<8: continue
            last=t; T=near(tp,t); B=near(bo,t); out.append((round(t),(round(x),round(y)),'tank %.0f'%math.dist((x,y),T[1:]),'boss %.0f'%math.dist((x,y),B[1:]) if B else ''))
        print('   ',g,out)
    tg=C.Counter()
    for e in P['ev']:
        if e[2]=='damage' and e[3]=='done' and 0<=e[0]-a<=90 and e[1] in P['mem']: tg[P['mem'][e[1]][:4],e[4].get('target_entry')]+=e[4]['amount']/1e6
    print('   first 90 s damage M:',{f'{m} {t}':round(v,1) for (m,t),v in tg.most_common(16)})
