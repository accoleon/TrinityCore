# point 3: which damage dealers' lines moved between the i1903nf-window set and this one, key by key
from split import *
import statistics as st, sqlite3
SETS=[x.split('=') for x in sys.argv[1:]]
for run,spec in(("23351536","Rogue-Subtlety"),("24953478","Warrior-Arms"),("24953478","Rogue-Subtlety"),("23351536","Warrior-Arms")):
    R=refside(run); S=set(R['members'].values()); N=R['names']; print("\n##",run,spec)
    def one(o,db=None):
        m=next(x for x,s in o['members'].items() if s==spec); a=stack0(o['hits'])
        if a is None: return None
        T=Counter(); n=set()
        for h in o['hits']:
            if h[1]==m and a<=h[0]<a+60: T[nm(h[2],N)]+=h[3]/6e7*1e3
        en={h[5] for h in o['hits'] if a<=h[0]<a+60}
        allp=sum(h[3] for h in o['hits'] if a<=h[0]<a+60)/6e4
        # seconds with 5 or more enemies struck by the party
        b=defaultdict(set)
        for h in o['hits']:
            if a<=h[0]<a+60: b[int(h[0])].add(h[5])
        big=sum(len(v)>=5 for v in b.values()); gap=[0]; ts=sorted(h[0] for h in o['hits'] if h[1]==m and a<=h[0]<a+60)
        idle=sum(max(0,y-x-2) for x,y in zip([a]+ts,ts+[a+60]))
        d=None
        if db: d=[round((t-o['start'])/1000-a) for t, in db.execute("select t from event_row where guid=? and ((feature='death' and type in('died','death')) ) and t between ? and ?",(m,o['start'],o['start']+(a+60)*1000))]
        return dict(tot=sum(T.values())/1,T=T,en=len(en),big=big,idle=round(idle,1),party=round(allp),a=a,d=d,last=round((ts[-1] if ts else a)-a))
    L=one(R); print('log',round(L['tot']),'enemies',L['en'],'s with 5+',L['big'],'idle s',L['idle'],'party',L['party'])
    G={}
    for name,base in SETS:
        O=pickle.load(open(base+'.pk','rb')); db=sqlite3.connect(base+'.sqlite'); G[name]=[]
        for o in O:
            if set(o['members'].values())!=S: continue
            v=one(o,db)
            if v: G[name].append(v); print(name,o['label'],round(v['tot']),{k:v[k] for k in('a','en','big','idle','party','last','d')})
        if G[name]: print('   median',round(st.median(x['tot'] for x in G[name])))
    ks=sorted({k for n in G for v in G[n] for k in v['T']},key=lambda k:-max(st.mean(v['T'][k] for v in G[n]) if G[n] else 0 for n in G))[:12]
    for k in ks: print(f"   {k[:26]:27} log {L['T'][k]:6.0f} | "+' | '.join(n+' '+' '.join(f"{v['T'][k]:5.0f}" for v in G[n]) for n in G))
