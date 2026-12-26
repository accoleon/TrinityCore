"""Arc Lightning of the corridor gathers in a set of keys: the tank's distance as it begins, how it ended, and the deaths. usage: arc.py PKL..."""
import pickle,math,sys,collections as C
A={1297778:'Arc Lightning',1297696:'Healing Breeze',1309919:'Frigid Roar',1246687:'Lightning Bolt'}
R=[x for f in sys.argv[1:] for x in pickle.load(open(f,'rb'))]
def td(x): return next((math.hypot(m['x']-x['x'],m['y']-x['y']) for m in x['mem'].values() if m['role']=='tank'),0)
def corridor(x): return x['entry']==245139 and 4790<=x['x']<=5010 and -4885<=x['y']<=-4830
keys=C.defaultdict(set)
for x in R: keys[x['route']].add((x['set'],x['inst']))
for rt in sorted(keys):
    v=[x for x in R if x['route']==rt]
    print(f'== {rt}: {len(keys[rt])} keys')
    for s,n in A.items():
        w=[x for x in v if x['spell']==s and (corridor(x) if s in(1297778,1246687) else True)]
        for a,b in(((0,30),(30,999)) if s in(1297778,1246687) else ((0,999),)):
            c=C.Counter(x['end'] for x in w if a<=td(x)<b); t=sum(c.values())
            print(f"  {n:15s} tank {a}-{b} yd: begun {t} ({t/len(keys[rt]):.2f} a key), completed {c['completed']}, stopped {c['interrupt']}, other {c['other']}")
