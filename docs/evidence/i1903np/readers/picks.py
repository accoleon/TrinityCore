"""picks.py [HEAL_LANDS...]: BotPriorityEnemy::Pick over the recorded stand_pack rows of the eight keys (creatures within the stack, their places and health): the seconds with an Earthwhisper Tender 241814 in the stack
and no Spirit of Hunger, and the share of them each entry is the priority enemy; with the recorded rows of the Keen-Eyed Striker (80 k on the others), with its present row (55 k), and with the healing priced."""
import sqlite3, json, pickle, glob, math, sys, collections as C
W='/home/accoleon/wowmidnight-runtime/evidence/i1903np/'; c=sqlite3.connect(f'file:{W}bots-events.sqlite?mode=ro',uri=True)
ROW={241808:(122700,0),241809:(37504,0),241813:(87965,17949),241814:(49563,0),241816:(78086,80000),241872:(95172,0),241874:(72013,1395),241876:(99283,60603),241911:(100943,154286),245855:(163490,153689),241869:(199463,74598),245752:(78086,80000)}
HP={}; L={}
for fn in glob.glob(W+'w/ours_b?.pkl'):
    D=C.Counter(); E={}; K=set()
    for t,sp,ro,s,u,e,a,kd in pickle.load(open(fn,'rb'))['dmg']:
        D[u]+=a; E[u]=e
        if kd: K.add(u)
    for u in K: L.setdefault(E[u],[]).append(D[u])
HP={e:sorted(v)[len(v)//2] for e,v in L.items()}
def run(striker,lands,share=.2,rep=29.0,hold=1.5):
    N=C.Counter(); sw=0
    for fn in sorted(glob.glob(W+'w/ours_*.pkl')):
        P=pickle.load(open(fn,'rb')); held=None; last=None; k=1.0 if P['key'][0]=='b' else 1.1**-4
        for t,p in c.execute("select t,payload from event where run_id=3 and subsystem='Group' and type='stand_pack' and payload like ? order by t",('%"instance_id":'+str(P['inst'])+',%',)):
            j=json.loads(p)
            if not j['stand']: held=None; continue
            U=[]
            for u in j['units'].split(';'):
                e,x,y,h=u.split(':')[:4]; e=int(e)
                if e not in ROW or e not in HP: continue
                x,y=float(x),float(y)
                if math.hypot(x-j['tank_x'],y-j['tank_y'])-1.5<=(14 if e==245855 else 8): U.append((e,x,y,float(h)/100*HP[e]*k))
            if len(U)<3 or any(u[0]==245855 for u in U) or not any(u[0]==241814 for u in U): held=None; continue
            most=max(u[3] for u in U); r=lambda e:(ROW[e][0],striker if e in(241816,245752) else ROW[e][1])
            cost=[(r(u[0])[1]+.3*r(u[0])[0])*k/1.05e6+.08*(u[3]/most)**2+(.08 if u[0]==241814 else 0) for u in U]; base=sum(cost); full=sum(HP[u[0]]*k for u in U); dps=1.05e6*len(U)**.45
            cost=[v+(share*lands/rep*full/dps*base if u[0]==241814 else 0) for v,u in zip(cost,U)]
            w=[5*cost[i]+sum(cost[m] for m,v in enumerate(U) if math.hypot(v[1]-u[1],v[2]-u[2])<=8) for i,u in enumerate(U)]; b=max(range(len(U)),key=lambda i:w[i])
            if held:   # the held creature: the nearest of its entry with about its health
                q=[i for i,u in enumerate(U) if u[0]==held[0] and abs(u[3]-held[3])<.25*HP[u[0]]*k]; i=min(q,key=lambda i:math.dist(U[i][1:3],held[1:3])) if q else None
                if i is not None and w[b]<=w[i]*hold: b=i
                elif i is not None: sw+=1
            held=U[b]; N[U[b][0]]+=1; N['n']+=.5; N['even']+=sum(u[0]==241814 for u in U)/len(U)
    n=sum(v for q,v in N.items() if isinstance(q,int)); return 'seconds %d'%N['n'],'switches from a living one %d'%sw,'even share of the Tenders %.2f'%(N['even']/n),{e:round(v/n,2) for e,v in N.most_common() if isinstance(e,int)}
print({e:round(v/1e6,1) for e,v in HP.items() if e in ROW})
print('recorded rows',*run(80000,0)); print('present rows',*run(55000,0))
for l in map(float,sys.argv[1:] or ['0.13','0.26','0.5']): print('healing priced, lands',l,*run(55000,l))
