# per logged spellhit (caster_entry != 0, kind dmg) of SPELL: the enemy_timer of that spell logged most recently before it
# (within 6 s, victim named in the line), its predicted hit (t + hit_ms, else t + land_ms) and the error (pred - hit).
# usage: oracle3.py events.sqlite spellid since_ms [-- also prints the older-code comparison: pred from land_ms]
import sqlite3,json,sys,re
db=sqlite3.connect('file:'+sys.argv[1]+'?mode=ro',uri=True)
sp=int(sys.argv[2]); since=int(sys.argv[3])
rows=db.execute("select t,type,payload from event where t>? and type in ('enemy_timer','spellhit') order by t",(since,)).fetchall()
preds=[];print('spell',sp)
print('hit_t victim amount absorbed | pred_t cast_ms land_ms hit_ms dist_yd | err_pred_hit_ms err_land_only_ms')
for t,ty,p in rows:
    d=json.loads(p)
    if ty=='enemy_timer' and d.get('spell')==sp: preds.append((t,d)); continue
    if ty!='spellhit' or d.get('spell')!=sp or not d.get('caster_entry') or d.get('kind')!='dmg': continue
    cand=[(pt,pd) for pt,pd in preds if 0<t-pt<=6000 and "'%s'"%d['victim'] in pd.get('victims','')]
    if not cand: print(t,d['victim'],d['amount'],d['absorbed'],'| no prediction in the 6 s before'); continue
    pt,pd=cand[-1]; hit=pd.get('hit_ms',pd['land_ms'])
    m=re.search(r"'%s'[^\[]*\[[^\]]*?hit_ms \d+; distance ([\d.]+)"%d['victim'],pd['victims']) or re.search(r"distance ([\d.]+)",pd['victims'])
    print(t,d['victim'],d['amount'],d['absorbed'],'|',pt,pd['cast_ms'],pd['land_ms'],hit,m.group(1) if m else '-','|','%+d'%(pt+hit-t),'%+d'%(pt+pd['land_ms']-t))
