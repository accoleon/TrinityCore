"""Why the healer walks while a member under 80 % is in reach: the owner of the step (timeline of steer/spacing/avoid/encounter/controller rows within 1.5 s before)."""
import sqlite3,json,math,collections
c=sqlite3.connect('file:/tmp/nj/nh/bots-events.sqlite?mode=ro',uri=True)
tot=collections.Counter(); tm=0; idle=0; both=collections.Counter()
for rt,inst,s0,k in c.execute('select route,instance_id,started_ms,id from keystone_run where run_id=4 order by 1').fetchall():
    if inst==10: continue
    M={g:r for g,r in c.execute('select guid,role from keystone_member where keystone_run=?',(k,))}; h=[g for g in M if 'heal' in M[g]][0]; t0=[g for g in M if M[g]=='tank'][0]
    P=collections.defaultdict(dict)
    for t,g,x,y,hp,mx in c.execute('select t,guid,x,y,hp,max_hp from member_sample where run_id=4 and instance_id=? and t between ? and ?',(inst,s0+60000,s0+180000)): 
        if g in M: P[(t-s0)//1000].setdefault(g,(x/100,y/100,hp/mx))
    ev=[((t-s0)/1000,f+'/'+ty,json.loads(p)) for t,f,ty,p in c.execute("select t,feature,type,payload from event_row where run_id=4 and guid=? and feature in ('steer','spacing','avoid','encounter','way','follow','lead') and type not in ('move_ability') and t between ? and ? order by t",(h,s0+55000,s0+180000))]
    prev=None
    for s in sorted(P):
        if h not in P[s]: continue
        a=P[s][h]; low=[g for g in P[s] if 0<P[s][g][2]<.8]
        if prev and low and math.dist(prev[:2],a[:2])>2:
            tm+=1; tk=math.dist(a[:2],P[s][t0][:2]) if t0 in P[s] else -1
            near=[e for e in ev if s-3<=e[0]<=s+1 and e[1] not in('order/controller',)]
            key=near[-1][1]+':'+str(near[-1][2].get('caller') or near[-1][2].get('what') or near[-1][2].get('why') or near[-1][2].get('reason') or near[-1][2].get('order') or '') if near else 'none'
            tot[key[:70]]+=1; both['tank '+('<15' if tk<15 else '15-30' if tk<30 else '30-40' if tk<40 else '>40')]+=1
        prev=a
print(tm,both); 
for k,v in tot.most_common(30): print(v,k)
