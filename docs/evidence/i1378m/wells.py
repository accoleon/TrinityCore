"""Gravity Well timelines and totals of Prey target fights: wells.py DB [--glob G] [--trace] [--spell AREA] [--entry N]."""
import argparse, json, math, sqlite3
p=argparse.ArgumentParser(); p.add_argument('db'); p.add_argument('--glob',default='*'); p.add_argument('--trace',action='store_true')
p.add_argument('--since',type=int,default=0)
a=p.parse_args(); c=sqlite3.connect(a.db)
TICK=1255854
tot=[0]*4; times=[]
print('bot wells escapes ticks inside_s fight_s done')
for guid,name in c.execute("SELECT guid,name FROM bot WHERE name GLOB ? ORDER BY name",(a.glob,)).fetchall():
    ev=[(t,f'{f}.{k}',x or 0,y or 0,json.loads(j)) for t,f,k,x,y,j in c.execute("SELECT t,feature,type,x,y,payload FROM event WHERE guid=? AND t>? ORDER BY id",(guid,a.since))]
    wells=[]                       # x, y, first t, escapes, ticks
    ticks=[t for t,k,x,y,j in ev if k=='damage.taken' and j.get('spell')==TICK]
    esc=[(t,j['hazard_x'],j['hazard_y']) for t,k,x,y,j in ev if k=='avoid.hazard' and j.get('source')=='Gravity Well' and j.get('what')=='ground']
    for t,hx,hy in esc:
        w=next((w for w in wells if math.hypot(w[0]-hx,w[1]-hy)<.05 and t-w[2]<60000),None)
        if not w: w=[hx,hy,t,0]; wells.append(w)
        w[3]+=1
    if not wells and not ticks: continue
    ends=[j['fight_ms']/1000 for t,k,x,y,j in ev if k=='hunt.end' and j.get('fight_ms')]
    done=sum(k=='hunt.end' for t,k,x,y,j in ev)
    # the ticks come every 0.5 s while the bot is inside
    print(name,len(wells),len(esc),len(ticks),round(len(ticks)*.5,1),ends,done)
    tot[0]+=len(wells);tot[1]+=len(esc);tot[2]+=len(ticks);times+=ends
    if a.trace:
        for w in wells:
            print('  well',round(w[0],1),round(w[1],1))
            for t,k,x,y,j in ev:
                if not w[2]-2500<=t<=w[2]+9000: continue
                if k in ('damage.done','damage.white','heal.done','heal.taken','owner.refused') : continue
                if k=='damage.taken' and j.get('spell')!=TICK: continue
                s=' '.join(f'{q}={round(v,1) if isinstance(v,float) else v}' for q,v in j.items() if q in ('what','source','caller','owner','why','spell','target_yd','radius','dst_x','dst_y','move_x','move_y','goal_x','goal_y','spot_x','spot_y','held_ms','ms','reason','gate','distance'))
                print(f'   {t-w[2]:6d} {k:26} at {x:.1f} {y:.1f} d={math.hypot(x-w[0],y-w[1]):5.1f} {s}'[:230])
if tot[0]: print(f'total wells {tot[0]} escapes/well {tot[1]/tot[0]:.2f} ticks/well {tot[2]/tot[0]:.2f} median fight {sorted(times)[len(times)//2] if times else 0}')
