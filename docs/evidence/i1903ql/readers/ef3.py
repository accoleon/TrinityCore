from w import *
import math
for p,sp,a,b,E in(('ba','Elemental',156,196,(4144.1,-5131.1)),('ba','Arms',169,196,(4144.1,-5131.1)),('bc','Elemental',182,206,(4145.2,-5125.1))):
    P=next(mj.load('qf/p',[p]));g0={v:k for k,v in P['mem'].items()}[sp];n=C.Counter();ex={};tr=[];last=-9;tg=C.Counter()
    for t,g,f,y,d,x,z in P['ev']:
        if g!=g0 or not a<=t<=b: continue
        if x and t-last>=4: last=t;tr.append((round(t),round(math.hypot(x-E[0],z-E[1]))))
        if f=='damage' and y=='done': tg[d.get('target','')[:12]]+=1
        if f in('damage','heal','stat') or y in('cast_verified',):continue
        w=str(d.get('what') or d.get('result') or d.get('state') or '')[:22]
        k=(f,y,w,str(d.get('why') or d.get('reason') or '')[:40],str(d.get('target') or d.get('entry') or d.get('target_entry') or '')[:18]);n[k]+=1
    print('==',p,sp,'yd to effigy',tr,'hits',tg.most_common(5))
    for k,v in n.most_common(400):
        if k[0] in('target','steer','spacing','way','controller','facing') and k[1] not in('melee_side_facing',) : print('  ',v,k) if list(n).index(k)<400 and (v>=1) and (k[0]=='target' or 'Effigy' in k[4] or '245567' in k[4] or k[1] in('party_sight','order')) else None
