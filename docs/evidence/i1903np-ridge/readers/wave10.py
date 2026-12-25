# per 10 s after the snow field's first blow: creatures struck and damage (M), ours beside the log. usage: wave10.py DB RUN
import sys,sqlite3,pickle
from parts import *
refs={r['run']:r for r in pickle.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903nm-spirit/work/refs.pkl','rb'))}
d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=int(sys.argv[2])
def line(x,i,j):
    a=x['b'][i]; z=x['b'][j] or x.get('now')
    if a is None: return '-'
    o=[]
    t=a
    while t<z:
        e=[v for v in x['ev'] if t<=v[0]<t+10]; o.append(f"{len({v[3] for v in e if v[2]!=246591})}/{sum(v[1] for v in e)/1e6:.0f}"); t+=10
    return ' '.join(o)
last=None
for i,j,n in((1,2,'valley'),(2,3,'snow'),(3,4,'ridge')):
    print('=====',n)
    for inst,route,st in d.execute("select instance_id,route,started_ms from keystone_run where run_id=? order by route,instance_id",(run,)).fetchall():
        x=ours(d,run,inst,route,st)
        if route!=last: print(route,'LOG',line(log(route,refs),i,j)); last=route
        if x: print('   ',inst,line(x,i,j))
    last=None
