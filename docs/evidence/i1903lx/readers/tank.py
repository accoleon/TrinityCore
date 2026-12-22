exec(open('/home/accoleon/wowmidnight-runtime/evidence/i1903lx/work/shel.py').read().split("S=C.Counter()")[0])
import sys
want=[tuple(map(int,a.split(','))) for a in sys.argv[1:]]
for t,g,d,x,y in H:
    if not d['tank'] or (d['instance_id'],d['cycle']) not in want: continue
    print('=====',(d['instance_id'],d['cycle']),'wind at',t,'idx',d['index'],round(x),round(y),d.get('spot_yd'))
    last=None
    for tt,f,ty,p,px,py in c.execute("select t,feature,type,payload,x,y from event where guid=? and t between ? and ? order by t,id",(g,t-14000,t+10000)):
        k=f+'.'+ty
        if f in('heal','damage','timeline','dispel','metrics','facing','cooldown','trinket') or k in('rotation.cast_verified','rotation.cast_unverified','rotation.pool','follow.stop','controller.defensive_hit','rotation.cast','spacing.party_sight','pull.capacity'): continue
        if k==last and k in('spacing.posture','pull.stand_pack'): continue
        last=k; q=p[1:].replace('"','').replace('Creature-0-1-2825-0-','')
        print(f"  {(tt-t)/1000:6.2f} ({px or 0:.0f},{py or 0:.0f}) {k} {q[:190]}")
