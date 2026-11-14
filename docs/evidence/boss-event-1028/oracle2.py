# predicted hit (event t + hit_ms, or land_ms when no flight) vs the nearest logged spellhit of the same spell.
# usage: oracle2.py events.sqlite spellid [since_ms]
import sqlite3,json,sys,re
db=sqlite3.connect('file:'+sys.argv[1]+'?mode=ro',uri=True)
sp=int(sys.argv[2]); since=int(sys.argv[3]) if len(sys.argv)>3 else 0
rows=db.execute("select t,type,payload from event where t>? and type in ('enemy_timer','spellhit') order by t",(since,)).fetchall()
hits=[(t,json.loads(p)) for t,ty,p in rows if ty=='spellhit']
hits=[(t,d) for t,d in hits if d.get('spell')==sp and d.get('caster_entry') and d.get('kind')=='dmg']
print('spell',sp,'hits logged',len(hits))
print('pred_t  cast_ms land_ms hit_ms distance  victim  nearest_hit_t err_ms(pred-hit) absorbed')
for t,ty,p in rows:
    if ty!='enemy_timer': continue
    d=json.loads(p)
    if d.get('spell')!=sp: continue
    hit=d.get('hit_ms',d['land_ms']); pred=t+hit
    m=re.search(r"distance ([\d.]+)",d.get('victims',''))
    near=min(hits,key=lambda h:abs(h[0]-pred)) if hits else None
    if near and abs(near[0]-pred)<=3000:
        print(t,d['cast_ms'],d['land_ms'],hit,m.group(1) if m else '-',near[1].get('victim'),near[0],'%+d'%(pred-near[0]),near[1].get('absorbed'))
    else: print(t,d['cast_ms'],d['land_ms'],hit,m.group(1) if m else '-','-','-','nomatch')
