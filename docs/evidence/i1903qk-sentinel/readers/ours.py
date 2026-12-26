import sys,re,sqlite3,json,math,collections,statistics
name=sys.argv[1]; d=sqlite3.connect(name+'.sqlite'); RUN=int(sys.argv[2]); V='-v' in sys.argv
log=open(name+'-Server.log',errors='replace').read().split('\n')
born=[];end=[];storm=collections.defaultdict(list)
for l in log:
    m=re.search(r'\[(\d+)\] i(\d+) Fractured Shivercore.*died: Rimeshatter \d+ at ([\d.-]+) ([\d.-]+)',l)
    if m: born.append((int(m[1]),int(m[2]),float(m[3]),float(m[4]))); continue
    m=re.search(r'\[(\d+)\].*instance (\d+): Rimeshatter at ([\d.-]+) ([\d.-]+) ends with (\d+)',l)
    if m: end.append((int(m[1]),int(m[2]),float(m[3]),float(m[4]),int(m[5]))); continue
    m=re.search(r'\[(\d+)\].*instance (\d+): event Frozen Tempest spell \d+ result 0',l)
    if m: storm[int(m[2])].append(int(m[1]))
# offset by the lane's landing events
S=d.execute("select t from event_row where run_id=? and type='soak' and feature='controller' and payload like '%\"spell\":1263585%' order by t",(RUN,)).fetchall()
c=collections.Counter()
for e in end:
    for (t,) in S: c[round((t-e[0])/100)]+=1
o0=c.most_common(1)[0][0]*100; off=statistics.median([t-e[0] for e in end for (t,) in S if abs(t-e[0]-o0)<150])
K={i:(r,s) for i,r,s in d.execute('select instance_id,route,started_ms from keystone_run where run_id=?',(RUN,))}
SP=dict(d.execute('select guid,spec from keystone_member')); ROLE=dict(d.execute('select guid,role from keystone_member'))
from collections import Counter
sm=Counter(); 
def boss(i,t):
    r=d.execute("select c.x/100.0,c.y/100.0 from creature_sample c join unit u on u.id=c.unit where run_id=? and instance_id=? and u.entry=244100 and t between ? and ? order by abs(t-?) limit 1",(RUN,i,t-3000,t+3000,t)).fetchone(); return r
rows=[]
for b in born:
    i=b[1]; t=b[0]+off; e=next((x for x in end if x[1]==i and abs(x[2]-b[2])<.2 and abs(x[3]-b[3])<.2 and 0<=x[0]-b[0]<7000),None)
    tend=t+6000; st=[s+off for s in storm[i]]; bp=boss(i,tend); yd=math.hypot(bp[0]-b[2],bp[1]-b[3]) if bp else -1
    ph='free'
    for s in st:
        if s-0<=tend<=s+12200: ph='storm%+.1f'%((tend-s)/1000)
        elif s+12200<tend<=s+18500: ph='after%+.1f'%((tend-s-12000)/1000)
    O=[(tt,g,json.loads(p)) for tt,g,p in d.execute("select t,guid,payload from event_row where run_id=? and type='order' and feature='controller' and instance_id=? and t between ? and ? and payload like '%\"spell\":1263585%'",(RUN,i,t-200,tend+2500))]
    # orders of this circle by its cast id: land time matches
    ids=collections.OrderedDict()
    for tt,g,p in O:
        if p['state']=='issued' and abs(tt+p['land_in_ms']-tend)<700: ids[p['order_id']]=[g,tt]
    ch=[]
    for oid,(g,tt) in ids.items():
        ss=[(round((x-tend)/1000,1),p['state']+(':'+p['reason'] if p['reason'] else '')) for x,gg,p in O if p['order_id']==oid and p['state']!='accepted']
        ch.append((ROLE[g],SP[g],ss,[p['side'] for x,gg,p in O if p['order_id']==oid][0]))
    alive=[]
    res='none' if e is None else 'n=%d'%e[4]
    det=d.execute("select count(*),max(100*(health_removed+absorbed)/max_hp),sum(killed) from damage_taken where run_id=? and instance_id=? and spell=1263597 and t between ? and ?",(RUN,i,tend-600,tend+800)).fetchone()
    key=('free' if ph=='free' else ph[:5], 'ordered' if ch else 'NOORDER', 'removed' if e is None else 'soaked' if e[4] else 'EMPTY'); sm[key]+=1
    rows.append((K[i][0],i,(tend-K[i][1])/1000,ph,round(yd,1),res,det,ch))
for r in sorted(rows,key=lambda r:(r[0],r[1],r[2])):
    if V or r[5]=='n=0' or not r[7] : print(r[0],'i%d'%r[1],'end %.1f'%r[2],r[3],'yd from boss',r[4],r[5],'deton',r[6],r[7])
print(name,'circles',len(rows)); 
for k,v in sorted(sm.items()): print('  ',k,v)
