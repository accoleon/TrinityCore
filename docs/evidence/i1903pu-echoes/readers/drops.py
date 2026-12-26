"""Drop spots: walk from the mark, distance to the floor's centre, to the boss at the drop, and to the place the party stands in at later Onslaughts (within the Echo's life). drops.py logs.json Server.log"""
import json,sys,math,re,bisect,collections as C,statistics as st
CX,CY=4992,-4850
def q(v): v=sorted(v); return 'n%d p10 %.1f med %.1f p90 %.1f'%(len(v),v[len(v)//10],st.median(v),v[int(len(v)*.9)]) if v else '-'
def rep(tag,D,O,last=100):
    near=[]
    for t,p in O:
        ds=[math.dist(p,d[1]) for d in D if d[0]<t and t-d[0]<95]
        if ds: near.append(min(ds))
    print(tag,'| walk',q([d[2] for d in D if d[2] is not None]),'| centre',q([math.dist(d[1],(CX,CY)) for d in D]),'| nearest drop to the party at Onslaught',q(near),['%.0f'%x for x in near])
    return near
def path(ps): return sum(math.dist(a,b) for a,b in zip(ps,ps[1:]))
L=json.load(open(sys.argv[1])); A=[];An=[]
for run,r in L.items():
    T=lambda e:(e['timestamp']-r['t0'])/1000; pl=set(r['meta']['fights'][0]['friendlyPlayers']); pos=C.defaultdict(list)
    for k in('taken','casts'):
        for e in r[k]:
            if 'x' in e: pos[e['sourceID'] if e.get('resourceActor')==1 else e['targetID']].append((T(e),e['y']/100,-e['x']/100))
    for v in pos.values(): v.sort()
    def at(w,t):
        v=pos[w]; i=bisect.bisect(v,(t,)); return min(v[max(0,i-1):i+1],key=lambda x:abs(x[0]-t))
    op={};D=[]
    for e in r['debuffs']:
        if e['abilityGameID']==1242869:
            if e['type']=='applydebuff': op[e['targetID']]=T(e)
            elif e['type']=='removedebuff' and e['targetID'] in op:
                a=at(e['targetID'],op[e['targetID']]); b=at(e['targetID'],T(e)); D.append((T(e),b[1:],math.dist(a[1:],b[1:])))
    O=[];last=-9
    for e in r['taken']:
        if e['abilityGameID']==1297793 and e['targetID'] in pl and 'x' in e:
            if T(e)-last>5: O.append((T(e),[])) 
            last=T(e); O[-1][1].append((e['y']/100,-e['x']/100))
    O=[(t,(st.mean(p[0] for p in v),st.mean(p[1] for p in v))) for t,v in O]
    An+=rep(run,D,O); A+=D
print('LOGS walk',q([d[2] for d in A]),'centre',q([math.dist(d[1],(CX,CY)) for d in A]),'near',q(An))
D=C.defaultdict(list);O=C.defaultdict(list);M={}
for l in open(sys.argv[2],errors='replace'):
    m=re.search(r'\[(\d+)\] i(\d+) (.*)',l)
    if not m: continue
    t,i,s=int(m[1])/1000,m[2],m[3]
    if 'Echoing Maul marks' in s:
        for n,x,y in re.findall(r'(\w+) \(([-\d.]+), ([-\d.]+)\) result',s): M[i,n]=(float(x),float(y))
    if m2:=re.search(r'mark expires on (\S+) at \(([-\d.]+), ([-\d.]+)\)',s):
        p=(float(m2[2]),float(m2[3])); D[i].append((t,p,math.dist(M[i,m2[1]],p) if (i,m2[1]) in M else None))
    if m2:=re.search(r"leaps behind (\S+) to \(([-\d.]+), ([-\d.]+)",s): O[i].append((t,(float(m2[2]),float(m2[3]))))
A=[];An=[]
for i in D: An+=rep('i'+i,D[i],O[i]); A+=D[i]
print('OURS walk',q([d[2] for d in A if d[2]]),'centre',q([math.dist(d[1],(CX,CY)) for d in A]),'near',q(An))
