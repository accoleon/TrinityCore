# `none` shelter rows by place: at the area's entrance (x < 4345) or inside it; the nearest patch centre, seconds to the wind, wind ticks in the 16 s after, killed. usage: nonewhere.py <sqlite> <run> [names json]
import sqlite3,json,sys,collections
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); R=int(sys.argv[2]); nm=dict(c.execute('select guid,name from bot'))
if len(sys.argv)>3: nm={int(a):b for a,b in json.load(open(sys.argv[3])).items()}
S=[(4423.1,-5575.2),(4402.7,-5531.5),(4423.1,-5506.5),(4517.7,-5538.7),(4499,-5533.3),(4523.4,-5498.2),(4533.6,-5515.9),(4456.5,-5457.8),(4467.9,-5394.1),(4488.1,-5344.6),(4539.8,-5375.1)]
C=collections.Counter()
for t,g,p in c.execute("select t,guid,payload from event where run_id=? and feature='shelter' and type='target' and json_extract(payload,'$.result')='none' order by t",(R,)).fetchall():
    q=json.loads(p); x,y=q['x'],q['y']; w=c.execute("select count(*),max(json_extract(payload,'$.killed')),sum(json_extract(payload,'$.damage')*100.0/json_extract(payload,'$.max_hp')) from event where run_id=? and guid=? and t between ? and ? and feature='damage' and type='taken' and json_extract(payload,'$.spell')=1252825",(R,g,t,t+16000)).fetchone()
    k='entrance' if x<4345 else 'inside'; C[k,'rows']+=1; C[k,'killed']+=bool(w[1]); d,i=min((((x-a)**2+(y-b)**2)**.5,i) for i,(a,b) in enumerate(S))
    if k=='inside': print(nm[g][:4]+nm[g][-2:],'(%d,%d)'%(x,y),'nearest patch',i,'%d yd'%d,'wind in %.1f s'%(q['ms_until_wind']/1000),'ticks',w[0],'health lost %d %%'%(w[2] or 0),'killed',bool(w[1]))
print(dict(C))
