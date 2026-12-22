"""tl.py RUN SUFFIX FROM TO [STEP] - every STEP seconds: creatures alive by entry (health unknown), tank's place, the last pull.leftover and hold rows"""
import sys; from lib import *
p=load(sys.argv[1])[sys.argv[2]]; a,b=int(sys.argv[3]),int(sys.argv[4]); q=int(sys.argv[5]) if len(sys.argv)>5 else 10; G=grid(p); act=set(G['act'])
for s in range(a,b,q):
    ev=C.Counter(p['entry'][u] for u in G['A'][s]); tk=[x for x in p['pos']['Brewmaster'] if x[0]<=s+1]; r=[]
    for t,k,K,x in p['rows']:
        if s<=t<s+q and K in('pull.leftover','pull.pull','pull.engaged','death.died','pull.held','gate.gate','lead.hold','pull.patrol_wait','pull.capacity') : r.append(K.split('.')[1][:8]+':'+str(x.get('result') or x.get('spawn_id') or '')+('/'+str(x['why']) if x.get('why') else '')+(f"#{x['route_pull']}" if x.get('route_pull') else ''))
    print(s,'F' if s in act else '-',dict(ev),tuple(map(round,tk[-1][1:3])) if tk else '',sum(G['D'][k][x] for k in ALL for x in range(s,s+q))//(q*10000)/100,' '.join(r)[:230])
