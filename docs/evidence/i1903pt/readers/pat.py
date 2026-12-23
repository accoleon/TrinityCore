from plib import *
import collections
PM=collections.defaultdict(list)
for t,p in db.execute("select t,payload from event where run_id=3 and feature='pull' and payload like '%\"patrol_moves\"%' order by t"):
    j=json.loads(p);PM[j['instance_id']].append((t,j))
for k,P in sorted(PR.items()):
    ch=sorted(P['chain']+PM[P['inst']],key=lambda z:z[0])
    for i,(t,c) in enumerate(ch):
        if c['result']=='patrol_moves':
            nx=next((b for b in ch[i:] if b[1]['result']=='begin'),None)
            st=next((b for b in ch[i:] if b[1]['result']=='stand'),None)
            q=[]
            for dt in range(0,24,3):
                r=spat(P,t+dt*1000,1500);p=pos(P['m']['Rogue-Subtlety'],t+dt*1000,1500)
                q.append('%d/%s'%(d2(c['x'],c['y'],r[4],r[5]) if r else -1,'%.0f'%d2(*p,c['x'],c['y']) if p else '-'))
            print(k,int(t),'ch',c['chain'],'next begin %.1f s'%((nx[0]-t)/1000) if nx else '','next stand %.1f s'%((st[0]-t)/1000) if st else '','spot to tank / rogue every 3 s',q)
