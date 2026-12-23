# the healer's defensive orders at Onslaught and its Blessings of Sacrifice: the recorded projection with the healing between the hits counted, and the caster rule
import sys, collections as C; sys.path.insert(0,'/tmp/rc/ev/i1903qz/readers'); import mj
c=C.Counter(); rows=[]
for d,lab in (('/tmp/rc/pz','qz'),('/tmp/rc/pr','qr')):
    for P in mj.load(d):
        hl=[g for g,s in P['mem'].items() if s=='Holy'][0]
        for k,x in enumerate([x for x in P["enc"] if x[0]=="Nalorakk"],1):
            land={}
            for e in P['ev']:
                if x[1]<e[0]<=x[2] and e[1]==hl and e[2:4]==('controller','order') and e[4]['kind']=='defensive' and e[4]['driver_spell'] in(1297792,1297793):
                    y=e[4]
                    if y['state']=='issued': land[y['order_id']]=[lab,P['s'],k,round(e[0]-x[1],1),y['spell'],round(y['projected_pct'],1),'-']
                    elif y['order_id'] in land and y['state'] in('landed','cancelled','missed','failed'): land[y['order_id']][6]=y['state']
            rows+=land.values()
for r in rows:
    if r[6]=='landed':
        new=r[5]+16; kept=new>0; c['gone (over 10 %)' if new>=10 else 'kept for the marks (over 0)' if kept else 'still ordered']+=1
        print(*r,'-> with 16 % healed between the hits',round(new,1))
print(c)
