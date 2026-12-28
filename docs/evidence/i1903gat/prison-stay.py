import sqlite3,json,collections
P='/home/accoleon/.claude-personal/jobs/dfafac33/tmp/'
# each dealer's stay for a prison: how long, and whether a prisoner of the party was struck by that Pulverize
out=[]
for db in('zba','zbb','zbc','zbd'):
  c=sqlite3.connect(f'file:{P}{db}.sqlite?mode=ro',uri=True)
  hz=c.execute("select t,guid,instance_id,payload from event_row where type='hazard' and payload like '%1240280%' order by t").fetchall()
  st=[(t,g,i,json.loads(p)) for t,g,i,p in hz if '"stay_for_prison"' in p]
  for t,g,i,p in st:
    nx=[(u,json.loads(q)) for u,h,j,q in hz if h==g and j==i and t<u<t+4500 and '"what":"ground"' in q][:1]
    if not nx: continue
    u,q=nx[0]; land=t+p['cast_left_ms']
    held=c.execute("select count(*) from event_row where instance_id=? and type='hazard' and t between ? and ? and payload like '%strike_landed%1240280%\"held\":true%' and payload not like '%edge_yd\":-%'",(i,land-600,land+600)).fetchone()[0]
    out.append((db,i,(land-u)/1000,p['path_yd'],q.get('path_yd') or q.get('distance'),held))
print(len(out)); 
import statistics as s
L=[o[2] for o in out]; print('left before landing s: median',s.median(L),'>3s',sum(x>3 for x in L),'2.5-3',sum(2.5<x<=3 for x in L),'<2.5',sum(x<=2.5 for x in L))
H=[o for o in out if o[5]]; print('with a member held inside at the landing',len(H),[ (o[0],o[1],round(o[2],1),round(o[3],1)) for o in H][:24])
