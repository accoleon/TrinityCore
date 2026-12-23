# for every effigy second away (>13 yd from tank): nearest member yd; orders open?; spawn context. Summaries per effigy, both sets
import sys,math,collections as C;sys.path.insert(0,'readers')
from mj import load
for d in('po','no'):
  tot=C.Counter()
  for P in load(d):
    m=P['mem'];pos={};E={};op={};dead=set();boss=[(a,b or 1e9) for _,a,b,_,_ in [x[:5] for x in P['enc']]]
    nxt=0
    for e in P['ev']:
        q=e[4]
        if e[1] and e[5]: pos[m[e[1]]]=(e[5],e[6])
        if e[2]=='death':
            if e[3]=='died':dead.add(m[e[1]])
            elif e[3]=='revived':dead.discard(m[e[1]])
        if e[3] in('enemy_cast','enemy_cast_begin') and q.get('caster_entry')==245567 and q.get('caster_x'):
            x=E.setdefault(q['caster_guid'],dict(xy=(q['caster_x'],q['caster_y']),t0=e[0],end=None,last=e[0]));x['last']=e[0]
        if e[2]=='damage' and e[3]=='done' and q['target_entry']==245567 and q['killed']:
            g=int(q['target_guid'].split('-')[-1],16)
            if g in E:E[g]['end']=e[0]
        if e[3]=='order' and q.get('target_entry')==245567:
            if q['state'] in('issued','accepted','fired'):op[q['order_id']]=q['target_guid']
            else: op.pop(q['order_id'],None)
        if e[0]>=nxt:
            nxt=e[0]+1
            for g,x in E.items():
                if x['end'] or e[0]-x['last']>7: continue
                D={k:math.dist(v,x['xy']) for k,v in pos.items() if k not in dead}
                if not D or 'Blood' not in D: continue
                b=any(a<=e[0]<=z for a,z in boss)
                near=min(D.values()); tk=D['Blood']
                c='boss' if b else 'trash'
                z='near' if tk<=13 else 'away: nearest member <=30' if near<=30 else 'away: nearest 30-40' if near<=40 else 'away: nearest >40'
                tot[(c,z,'ordered' if g in op.values() else 'none')]+=1
  print(d);[print('  ',k,v) for k,v in sorted(tot.items())]
