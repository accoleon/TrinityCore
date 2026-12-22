"""spirits.py DIR: every Spirit of Hunger and Thornclaw Gatherer of the seven logs: first hit, place, the fight round it, its death."""
import json,sys,math
D=sys.argv[1]; want={245855}
PATH=[(4161.4,-5116.5),(4167.6,-5133.2),(4194.3,-5151.5),(4167.6,-5133.2),(4161.4,-5116.5),(4162.1,-5090.8),(4167,-5071.4),(4162.1,-5090.8),(4161.4,-5116.5)]
PATH0=[(4300.1,-5078),(4308.8,-5053.2),(4316.5,-5015.4),(4308.8,-5053.2),(4300.1,-5078),(4300.3,-5094.4),(4296.3,-5114.5),(4299.5,-5130.6),(4296.3,-5114.5),(4300.3,-5094.4),(4300.1,-5078)]
def dist(p,path):
    b=1e9
    for (ax,ay),(bx,by) in zip(path,path[1:]):
        L=(bx-ax)**2+(by-ay)**2; f=max(0,min(1,((p[0]-ax)*(bx-ax)+(p[1]-ay)*(by-ay))/L)); b=min(b,math.hypot(p[0]-ax-f*(bx-ax),p[1]-ay-f*(by-ay)))
    return b
for c,f in json.load(open(D+'/runs.json')):
    d=json.load(open(f'{D}/{c}.json')); A=d['A']; s0=d['f']['startTime']; pl=set(map(str,d['f']['friendlyPlayers']))
    npc=lambda i:A.get(str(i),['','',0])[2] if A.get(str(i),[''])[0]=='NPC' else 0
    first={};last={};died={};pos={}
    for e in d['dd']+d['dt']:
        k='dd' if npc(e.get('targetID')) else 'dt'
        i,n=(e['targetID'],e.get('targetInstance',0)) if k=='dd' else (e['sourceID'],e.get('sourceInstance',0))
        if not npc(i): continue
        t=(e['timestamp']-s0)/1e3; u=(i,n)
        first[u]=min(first.get(u,1e9),t); last[u]=max(last.get(u,0),t)
        ra=e.get('resourceActor')
        if 'x' in e and ((k=='dd' and ra==2) or (k=='dt' and ra==1)): pos.setdefault(u,[]).append((t,e['y']/100,-e['x']/100))
    for e in d['de']:
        u=(e['targetID'],e.get('targetInstance',0)); died[u]=(e['timestamp']-s0)/1e3
    tank=None
    cnt={}
    for e in d['dt']:
        if e['abilityGameID']==1: cnt[e['targetID']]=cnt.get(e['targetID'],0)+1
    tank=max(cnt,key=cnt.get)
    tp=sorted(((e['timestamp']-s0)/1e3,e['y']/100,-e['x']/100) for e in d['dt'] if e['targetID']==tank and 'x' in e and e.get('resourceActor')==2)
    print('==',c,f,d['f']['keystoneLevel'],[ (round((p['startTime']-s0)/1e3),round((p['endTime']-s0)/1e3),p['name']) for p in d['f']['dungeonPulls']][:6])
    al=sorted((t,u) for u,t in first.items() if npc(u[0]) in want)
    for t,u in al:
        p=sorted(pos.get(u,[(t,0,0)]))[0]
        e=died.get(u,last[u])
        near=[q for q in tp if t<=q[0]<=e]
        with_=[(round(tt-t),A[str(v[0])][4]) for v,tt in first.items() if v!=u and tt<e and died.get(v,last[v])>t and npc(v[0])not in(245567,)]
        mean=lambda i:sum(q[i] for q in near)/max(1,len(near))
        q0=near[0] if near else (0,0,0); q1=near[-1] if near else (0,0,0)
        mn=[ (dist(q[1:],PATH),dist(q[1:],PATH0)) for q in near] or [(0,0)]
        import collections
        print(f'  {t:6.1f}-{e:6.1f} first at {p[1]:.0f},{p[2]:.0f} tank {q0[1]:.0f},{q0[2]:.0f} mean {mean(1):.0f},{mean(2):.0f} end {q1[1]:.0f},{q1[2]:.0f} tank-to-S-path min/max {min(a for a,b in mn):.0f}/{max(a for a,b in mn):.0f} N-path {min(b for a,b in mn):.0f}/{max(b for a,b in mn):.0f} with {dict(collections.Counter(n for _,n in with_))}')
