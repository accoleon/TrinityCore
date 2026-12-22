# deaths of members that stood on their spot: order spots, positions through the wind; and over the run: members unsheltered at the wind's start within 3 yd of their spot, by shelter index and via
import sqlite3,json,sys,collections
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); R=int(sys.argv[2]); nm=dict(c.execute('select guid,name from bot'))
if len(sys.argv)>3: nm={int(a):b for a,b in json.load(open(sys.argv[3])).items()}
A=collections.Counter(); B=collections.Counter(); ex=[]
for t,g,p,x,y in c.execute("select t,guid,payload,x,y from event where run_id=? and feature='shelter' and type='hold'",(R,)).fetchall():
    q=json.loads(p)
    o=c.execute("select t,payload from event where run_id=? and guid=? and feature='controller' and type='order' and t between ? and ? and json_extract(payload,'$.kind')='shelter' and json_extract(payload,'$.state')='issued' order by t desc limit 1",(R,g,t-25000,t)).fetchone()
    if not o: continue
    d=json.loads(o[1]); k=(d['shelter'],d['via']); A[k]+=1
    if not q['sheltered'] and 0<=q.get('spot_yd',-1)<=3:
        B[k]+=1; w=c.execute("select count(*),max(json_extract(payload,'$.killed')) from event where run_id=? and guid=? and t between ? and ? and feature='damage' and type='taken' and json_extract(payload,'$.spell')=1252825",(R,g,t,t+11000)).fetchone()
        ex.append((nm.get(g,'?')[:4]+nm.get(g,'?')[-2:],k,'spot (%.1f,%.1f)'%(d['spot_x'],d['spot_y']),'at (%.1f,%.1f)'%(x or 0,y or 0),'yd %.1f'%q['spot_yd'],q.get('why'),q.get('victim'),'arrived',d.get('arrived'),'wind ticks',w[0],'killed',w[1]))
print('holds',sum(A.values()),'unsheltered on the spot',sum(B.values()),{str(k):(n,A[k]) for k,n in B.items()})
for e in ex[:16]: print(*e)
