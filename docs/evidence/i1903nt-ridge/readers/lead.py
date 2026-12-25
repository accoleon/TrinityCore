# (a) each stand window's leading wait and each damage dealer's first press after it is taken off; (b) snow and ridge: seconds from the place's first blow to the stand and
# to the opening, ours beside the log's stand and first press. usage: lead.py DB RUN
import re,sys,json,sqlite3,pickle,collections as C
from parts import *
NOT={250,104,268,66,73,581,65,257,264,105,270,256,1468}
W=C.OrderedDict()
for m in re.finditer(r'^burst (route|boss) (\S+)/(\d+) \+(\d+) spec (\d+) \| (.*?)  # log ([\d.]+) s',GD,re.M):
    w=W.setdefault((m[1],m[2],int(m[3]),int(m[4])),dict(log=float(m[7]),st={})); w['st'][int(m[5])]=[(a.split('@')[0],float(a.split('@')[1])) for a in m[6].split(', ')]
seen=set(); num=C.Counter(); LOGW={}
for (kind,route,pull,s),w in W.items():
    num[route]+=1; f={sp:min([x for a,x in l if a not in('potion','haste')],default=None) for sp,l in w['st'].items() if sp not in NOT}; f={k:v for k,v in f.items() if v is not None}
    LOGW[route,num[route]]=(w['log']-s,w['log']+min(f.values(),default=0),s)
    if kind=='boss' or (route,pull) in seen: continue
    seen.add((route,pull))
    if f: L=min(f.values()); print(route,'w',num[route],'pull',pull,f'+{s} lead {s+L:.1f}','after it',{k:round(v-L,1) for k,v in f.items()})
refs={r['run']:r for r in pickle.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903nm-spirit/work/refs.pkl','rb'))}
d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=int(sys.argv[2])
print('window: seconds after the place began: ours stood/opened | log stand/first press')
for inst,route,st in d.execute("select instance_id,route,started_ms from keystone_run where run_id=? order by route,instance_id",(run,)).fetchall():
    x=ours(d,run,inst,route,st); 
    if not x: continue
    L=log(route,refs)['b']; o=[]
    for t,p in d.execute("select t,payload from event_row where run_id=? and instance_id=? and type='burst_window' order by t",(run,inst)):
        j=json.loads(p); t=(t-st)/1000
        if j['result'] in('stood','opened'):
            a=[(i,v) for i,v in enumerate(x['b'][:4]) if v is not None and i>=2 and v-5<=t<(x['b'][4] or 1e9)]
            if a:
                i,v=a[-1]; g=LOGW.get((route,j['window'])); o.append(f"w{j['window']} {j['result'][0]}{t-v:.0f} [{N[i][:5]}"+(f" log {g[0]-L[i]:.0f}/{g[1]-L[i]:.0f}]" if g and j['result']=='opened' else ']'))
    print(route,inst,' '.join(o))
