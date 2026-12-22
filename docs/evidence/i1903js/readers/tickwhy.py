"""tickwhy.py DIR DB:RUN SUFFIX..: each patch tick 1247367: whose movement had taken the member there: the last steer.leg caller and its age, posture, whether standing"""
import sys,os,bisect,math
D=sys.argv.pop(1); sys.path.insert(0,D+'/r'); from heart import *
W=C.Counter(); 
for s in sys.argv[2:]:
    try: P=party(s)
    except StopIteration: continue
    if not P: continue
    P['end']+=300e3 if not P['na'] else 0
    R=rows(P,['damage','steer','spacing','avoid','encounter']); last={}; post={}; land={}; carried={}
    cast=[(t-P['T'])/1e3 for t,p in c.execute("select t,payload from event where run_id=? and feature='timeline' and type='enemy_cast_begin' and t between ? and ? and payload like '%\"spell\":1296722,%'",(r,P['T'],P['end'])) if json.loads(p)['instance_id']==P['inst']]
    for t,m,f,ty,d,x,y in R:
        if f=='steer' and ty=='leg': last[m]=(t,d.get('caller'),d.get('dst_x'),d.get('dst_y'))
        elif f=='spacing' and ty=='posture': post[m]=(t,d.get('what'))
        elif f=='avoid' and d.get('what')=='carried': carried[m]=(t,d['chosen'],d['spot_x'],d['spot_y'])
        elif f=='damage' and ty=='taken' and d.get('spell')==1247366: land[m]=t
        elif f=='damage' and ty=='taken' and d.get('spell')==1247367:
            l=last.get(m,(0,'?',0,0)); q=[t-u for u in cast if 0<=t-u<16]; k=q[-1] if q else -1
            ph='own landing <3.6 s' if t-land.get(m,-99)<3.6 else ('during the cast' if 0<=k<4.3 else 'between')
            W[(ph,l[1])]+=1; print(f"{s} {t:.1f} {m} {ph} leg {l[1]} {t-l[0]:.1f} s ago, posture {post.get(m,(0,'?'))[1]}, cast+{k:.1f}, landing on him {t-land.get(m,-99):.1f}, carried {carried.get(m,(0,'-'))[1]} {t-carried.get(m,(0,))[0]:.1f}")
print(W.most_common())
