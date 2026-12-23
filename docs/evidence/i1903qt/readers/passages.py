"""passages.py PICKLES: each passage's order: seconds to the settle row, to the take step, to the walk step, to its result; the tank's yards from the order to the
place where it is concealed, and the last member's arrival there (within 12 yd of the tank at the cast)."""
import sys,json,math
sys.path.insert(0,'/tmp/qt/docs/evidence/i1903qf/readers'); import mj
for P in mj.load(sys.argv[1]):
    tk=next(g for g in P['mem'] if mj.role(P['mem'][g])=='tank'); pos={}; tr=[]
    cur=None
    for e in P['ev']:
        d=e[4]
        if e[1] in P['mem'] and e[5] is not None: pos[e[1]]=(e[5],e[6]); tr.append((e[0],e[1],e[5],e[6]))
        if e[2]!='passage' and not(e[2]=='controller' and d.get('kind')=='passage' and d.get('state')=='issued'): continue
        if e[2]=='controller':
            if e[1]==tk: cur=dict(t=e[0],p=d['passage'],at=pos[tk],rows=[])
            continue
        if cur is None: continue
        if e[3] in('settle','step','cast'): cur['rows'].append((e[3]+':'+str(d.get('step','')),round(e[0]-cur['t'],1),d.get('left_ms')))
        if e[3]=='cast': cur['cast']=(e[0],pos[tk])
        if e[3]=='result':
            c=cur.get('cast'); arr={}
            if c:
                for t,g,x,y in tr:
                    if cur['t']<=t<=c[0] and g not in arr and math.dist((x,y),c[1])<=6: arr[g]=t-cur['t']
            print(P['s'],P['lv'],'passage',cur['p'],round(cur['t']),d['result'],round(e[0]-cur['t'],1),'yd to cast',round(math.dist(cur['at'],c[1])) if c else None,cur['rows'],{P['mem'][g][:4]:round(v,1) for g,v in arr.items()})
            cur=None
