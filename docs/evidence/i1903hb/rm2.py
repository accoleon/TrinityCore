"""A member nearer than 20 yd at the turn is set at 20 yd (the wait point keeps off the stand). Replay of the members' closing rule over the recorded gathers: the second the wait point moves to the stand (recorded: stand_turn, stand_clear or the turn back; under the rule: the puller back and as near as the nearest member), and the lead of the first member at the stand over the puller."""
import g,math,statistics as S,collections as C
g.FILES=[(x,x+'.pkl') for x in('p50','p5','p6','c1','c2','c3','n1','s1','s2')]
rec=C.defaultdict(list);new=C.defaultdict(list)
for q in g.gathers(2):
    R=q['R'];tk=q['tank'];M=q['p']['members'];b=[t for t,gg,k,x,y,d in R if k=='pull.chain' and d['result']=='begin' and q['t0']-1<=t<q['t0']+5]
    if not b: continue
    t0=b[0];W=[(t-t0,gg,k,x,y,d) for t,gg,k,x,y,d in R if 0<=t-t0<60]
    sp=[d for t,gg,k,x,y,d in W if k=='pull.chain' and d['result']=='stand_plan' and t<3]
    if not sp or sp[0]['kind']!='party': continue
    s=(sp[0]['x'],sp[0]['y']);f=lambda *n:next((t for t,gg,k,x,y,d in W if k=='pull.chain' and d['result'] in n),None)
    reg=f('regroup');turn=f('stand_turn','stand_clear','regroup')
    if reg is None: continue
    arr=next((t for t,gg,k,x,y,d in W if gg==tk and x and t>=reg-1 and math.dist((x,y),s)<=12),None)
    if arr is None: continue
    tag=sp[0]['tagger'];out={g_ for g_,v in M.items() if v=='Outlaw' and tag}
    leads=[arr-t for t in [next((t for t,gg,k,x,y,d in W if gg==m and x and t>=8 and math.dist((x,y),s)<=12),None) for m in M if m!=tk and m not in out] if t is not None]
    # the rule on the recorded paths up to the recorded release
    pos={};rel=None
    for t,gg,k,x,y,d in W:
        if x: pos[gg]=(x,y)
        if t<turn or tk not in pos: continue
        m=[math.dist(pos[z],s) for z in M if z!=tk and z not in out and z in pos]
        if m and math.dist(pos[tk],s)<=max(min(m)-10,12) : rel=(t,min(m));break
    if rel is None: rel=(arr,12)
    # the nearest member's place when the recorded wait point moved
    pos={}
    for t,gg,k,x,y,d in W:
        if t>turn: break
        if x: pos[gg]=(x,y)
    near=min([math.dist(pos[z],s) for z in M if z!=tk and z not in out and z in pos] or [0])
    near0=near;near=max(near,20)
    # under the rule the member waits where it stood at the recorded turn: released when the puller is as near
    rel2=next((t for t,gg,k,x,y,d in W if gg==tk and x and t>=reg and math.dist((x,y),s)<=max(near-10,12)),arr)
    lead=arr-(rel2+max(0,near-12)/8.0)
    key='%s %d'%('built on' if q['run'] in('s1','s2','p5','c1','c2','c3') else 'judged',q['i'])
    rec[key].append(max([0]+leads));new[key].append(max(0,lead));print(q['run'],q['party'],q['i'],'nearest member %.0f yd at the turn; puller there %.1f; released under the rule %.1f; first member ahead by %.1f s, under the rule %.1f'%(near0,arr,rel2,max([0]+leads),max(0,lead)))
for k in sorted(rec): print(k,len(rec[k]),'median lead %.1f -> %.1f s, longest %.1f -> %.1f, 2 s and more %d -> %d'%(S.median(rec[k]),S.median(new[k]),max(rec[k]),max(new[k]),sum(x>=2 for x in rec[k]),sum(x>=2 for x in new[k])))
