"""geo.py: the dungeon's spawns, patrol paths and formations (spawns.tsv, paths.tsv from the world database)."""
import csv, math, collections, os
W=os.path.dirname(os.path.abspath(__file__))
S={}
for r in csv.DictReader(open(W+'/spawns.tsv'),delimiter='\t'):
    if '8' not in r['sd'].split(','): continue
    S[int(r['guid'])]=dict(guid=int(r['guid']),entry=int(r['entry']),name=r['name'],faction=int(r['faction']),x=float(r['x']),y=float(r['y']),z=float(r['z']),
        mt=int(r['mt']),wd=float(r['wd']),leader=int(r['leader']),ai=int(r['ai']),path=int(r['path']))
PATH=collections.defaultdict(list)
for r in csv.DictReader(open(W+'/paths.tsv'),delimiter='\t'): PATH[int(r['PathId'])].append((float(r['PositionX']),float(r['PositionY']),float(r['PositionZ']),int(r['Delay'])))
def pack(g): return S[g]['leader'] or g
def patrol(g):
    """The path the creature walks: its own, or its leader's when it walks in formation (0x200)."""
    s=S[g]
    if s['path'] and s['mt']==2 and len(PATH[s['path']])>1: return PATH[s['path']]
    l=s['leader']
    if l and l!=g and s['ai']&0x200 and l in S: return patrol(l)
    return None
def d3(a,b): return math.dist((a['x'],a['y'],a['z']),(b['x'],b['y'],b['z']))
def segdist(p,path):
    best=1e9
    for a,b in zip(path,path[1:]):
        L=sum((b[i]-a[i])**2 for i in range(3)); t=0 if L==0 else max(0,min(1,sum((p[i]-a[i])*(b[i]-a[i]) for i in range(3))/L))
        best=min(best,math.dist(p,[a[i]+t*(b[i]-a[i]) for i in range(3)]))
    return best
