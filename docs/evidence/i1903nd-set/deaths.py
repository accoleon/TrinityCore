import sqlite3,json,sys
p=sys.argv[1]; lim=float(sys.argv[2]) if len(sys.argv)>2 else 9e9; lo=float(sys.argv[3]) if len(sys.argv)>3 else 0
c=sqlite3.connect(f'file:{p}?mode=ro',uri=True); run=c.execute('select max(run_id) from run').fetchone()[0]
nm=dict(c.execute('select guid,name from bot')); st={}
for t,g,pl in c.execute("select t,guid,payload from event where run_id=? and subsystem='Group' and feature='run' and type='keystone'",(run,)):
    d=json.loads(pl)
    if d.get('result')=='running': st[(nm.get(g) or d.get('holder',''))[-2:]]=t
if not st: print('no running rows')
for t,g,pl in c.execute("select t,guid,payload from event where run_id=? and subsystem='Combat' and feature='death' and type='died' order by t",(run,)):
    d=json.loads(pl); n=nm[g]; s=(t-st.get(n[-2:],t))/1000
    if d.get('map')!=2825 or not lo<=s<=lim: continue
    print(n[-2:],round(s),n[:-2],d['killer_name'],d['killer_entry'],(round(d['x']),round(d['y'])),'att',d['attackers'],'hp%',round(d['hp_before']),'ready',[r[0] for r in d['ready']['own']],d['ready']['externals'])
