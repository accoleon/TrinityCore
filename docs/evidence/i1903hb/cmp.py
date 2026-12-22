"""The staged first gathers side by side: seconds from `begin` until 80 % of the creatures of the gather are struck or engaged (engaged by the party: first damage either way), length of the draw, stand, health the tank lost, creatures that swung at a member by stand+20 s, first non-tagger member within 12 yd of the stand before the puller, secure holds of the walk back, deaths up to stand+30 s. NEW=n1,h5 cmp.py"""
import g,math,statistics as S,collections as C
T=C.defaultdict(list)
for q in g.gathers(1):
    R=q['R'];tk=q['tank'];M=q['p']['members']
    b=[t for t,gg,k,x,y,d in R if k=='pull.chain' and d['result']=='begin' and t>=q['t0']-1][0]
    W=[(t-b,gg,k,x,y,d) for t,gg,k,x,y,d in R if 0<=t-b<75]
    f=lambda n:next((t for t,gg,k,x,y,d in W if k=='pull.chain' and d['result']==n),None)
    reg,st=f('regroup'),f('stand');sp=next(d for t,gg,k,x,y,d in W if k=='pull.chain' and d['result']=='stand_plan');s=(sp['x'],sp['y'])
    first={}
    for t,gg,k,x,y,d in W:
        u=d.get('target_guid') if k=='damage.done' else d.get('source_guid') if k=='damage.taken' else None
        if u and str(u).startswith('Creature') and t<=st+20: first.setdefault(u,t)
    n=next(d['pack'] for t,gg,k,x,y,d in W if k=='pull.chain' and d['result']=='begin')
    v=sorted(first.values());need=math.ceil(.8*n);e80=v[need-1] if len(v)>=need else None
    los=lambda a,e:sum(100*d['health_removed']/d['max_hp'] for t,gg,k,x,y,d in W if gg==tk and k=='damage.taken' and a<=t<e)
    sw={str(d.get('source_guid')) for t,gg,k,x,y,d in W if k=='damage.taken' and d['kind']=='melee' and gg in M and gg!=tk and t<=st+20}
    arr=next((t for t,gg,k,x,y,d in W if gg==tk and x and t>=reg-1 and math.dist((x,y),s)<=12),st)
    le=[(arr-t,M[m]) for m in M if m!=tk for t in [next((t for t,gg,k,x,y,d in W if gg==m and x and t>=6 and math.dist((x,y),s)<=12),None)] if t is not None]
    de=[M[gg] for t,gg,k,x,y,d in W if k=='death.died' and gg in M and t<=st+30]
    hold=sum(d.get('seconds') or 0 for t,gg,k,x,y,d in W if k=='pull.secure' and d.get('regroup') and d['result']!='begin')
    lead=max(le+[(0,'')]);row=(e80 or 99,reg,st,los(0,reg),los(reg,reg+5),los(0,st),len(sw),lead[0]);T[q['run']].append(row)
    print(q['run'],q['party'],'pack',n,'| 80%% fight %.1f | draw %.1f stand %.1f | lost in the draw %.0f%%, 5 s after %.0f%%, by the stand %.0f%% | swing at a member %d | first member ahead %.1f %s | held on the way back %.1f | dead by stand+30: %s'%(row+(lead[1],hold,de)))
for k,r in T.items(): print(k,'median: 80%% %.1f, draw %.1f, stand %.1f, lost %.0f/%.0f/%.0f, swingers %.1f, lead %.1f'%tuple(S.median(z[i] for z in r) for i in range(8)))
