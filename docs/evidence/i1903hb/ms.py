"""ours: members at the stand (12 yd of its spot) before the puller is back there"""
import g,math,statistics as S,sys,collections as C
g.FILES=[(x,x+'.pkl') for x in('p50','p5','p6','c1','c2','c3','n1','s1','s2')]
tot=C.Counter();leads=C.defaultdict(list)
for q in g.gathers(2):
    R=q['R'];tk=q['tank'];M=q['p']['members']
    b=[t for t,gg,k,x,y,d in R if k=='pull.chain' and d['result']=='begin' and q['t0']-1<=t<q['t0']+5]
    if not b: continue
    t0=b[0];W=[(t-t0,gg,k,x,y,d) for t,gg,k,x,y,d in R if 0<=t-t0<60]
    sp=[d for t,gg,k,x,y,d in W if k=='pull.chain' and d['result']=='stand_plan' and t<3]
    if not sp or sp[0]['kind']!='party': continue
    s=(sp[0]['x'],sp[0]['y'])
    f=lambda n:next((t for t,gg,k,x,y,d in W if k=='pull.chain' and d['result']==n),None)
    turn,reg,stand=f('stand_turn'),f('regroup'),f('stand')
    if reg is None: tot['no regroup']+=1;continue
    arr=next((t for t,gg,k,x,y,d in W if gg==tk and x and t>=reg-1 and math.dist((x,y),s)<=12),60)
    tot['gathers %d'%q['i']]+=1;out=[]
    for m,v in M.items():
        if m==tk: continue
        first=next((t for t,gg,k,x,y,d in W if gg==m and x and math.dist((x,y),s)<=12),None)
        if first is None or first>=arr: continue
        far=next((math.dist((x,y),s) for t,gg,k,x,y,d in reversed(W) if gg==tk and x and t<=first),0)
        h=[d for t,gg,k,x,y,d in W if gg==m and k=='damage.taken' and first<=t<arr and d['kind']=='melee']
        hs=[d for t,gg,k,x,y,d in W if gg==m and k=='damage.taken' and first<=t<arr]
        dead=[t for t,gg,k,x,y,d in W if gg==m and k=='death.died' and first<=t<arr+5]
        lost=100*sum(d['health_removed']/d['max_hp'] for d in hs)
        out.append('%s at %.1f lead %.1f tank %.0f yd off swings %d lost %.0f%%%s'%(v,first,arr-first,far,len(h),lost,' DIED %.1f'%dead[0] if dead else ''))
        leads[v].append(arr-first);tot[v]+=1;tot['hit']+=bool(h);tot['died']+=bool(dead)
        tot[v+' tank>12 & lead>=2']+=arr-first>=2
    if any('lead' in o for o in out): tot['gathers with a member first']+=1
    print(q['run'],q['party'],q['i'],'turn',turn and round(turn,1),'regroup %.1f tank back %.1f'%(reg,arr),'|',' ; '.join(out))
print(dict(tot));print({k:(len(v),round(S.median(v),1),round(max(v),1)) for k,v in leads.items()})
