"""Share of the swings on the tank that land, from the regroup to 25 s later: tank moving or still, and before or after the trinket Voracious Heart; the clock's replay."""
from g import *
import collections as C,bisect,math
A=C.defaultdict(lambda:[0,0]);o=[]
for q in gathers(1):
    R=q['R'];tk=q['tank'];t0=q['t0'];fd=q['deaths'][0][0] if q['deaths'] else 1e9
    reg=[(t,d) for t,g,k,x,y,d in R if k=='pull.chain' and d['result']=='regroup' and t>=t0]
    if not reg: continue
    reg,rd=reg[0]
    S=[(t,d) for t,g,k,x,y,d in R if k=='pull.stand_pack' and reg-.6<=t<=reg+26]; ts=[t for t,_ in S]
    tr=min([t for t,g,k,x,y,d in R if g==tk and k=='trinket.used' and t>=t0]+[1e9])
    clk=min([t for t,g,k,x,y,d in R if k=='pull.chain' and d['result']=='stand' and t>=reg]+[1e9])
    new=next((t for t,d in S if t>=reg and math.hypot(d['tank_x']-rd['wait_x'],d['tank_y']-rd['wait_y'])<=8),None)
    pool=next((t-reg for t,g,k,x,y,d in R if g==tk and k=='avoid.hazard' and d.get('what')=='ground' and t>=reg),None)
    o.append((q['run'],q['party'],'clock %s'%('never' if clk>reg+20 else '%.1f'%(clk-reg)),'replayed %.1f'%(new-reg),'first pool %s'%(round(pool,1) if pool is not None else None),'first death +%.0f'%(fd-reg)))
    for t,g,k,x,y,d in R:
        if g==tk and k=='damage.taken' and d['kind']=='melee' and reg<=t<=min(reg+25,fd):
            i=bisect.bisect_right(ts,t)-1
            if i<0: continue
            s=S[i][1]; land=d['damage']+d['absorbed']+d['staggered']>0
            key=('moving' if s.get('tank_moving') else 'still','trinket' if tr<=t<=tr+20 else 'no trinket')
            A[key][0]+=1;A[key][1]+=land
for z in o: print(*z)
for k,v in A.items(): print(k,v[0],'landed %.0f%%'%(100*v[1]/v[0]))
