"""plib.py: the tree's BotGatherProjection.h over the packs and models of the recorded keys."""
import sys,pickle,json,ctypes,subprocess,collections as C,statistics as S,re,os,math
sys.path.insert(0,'/tmp/i1903rt/pl'); import mj
TREE='/home/accoleon/wowmidnight/stacks/active/i1903rt/tree'; D=ctypes.c_double
SEED={241808:(122700,0,0),241809:(37504,0,0),241813:(87965,17949,418e3),241814:(49563,0,313e3),241816:(78086,55000,1071e3),241869:(199463,74598,745e3),241872:(95172,0,0),241874:(72013,1395,96e3),241876:(99283,60603,635e3),241911:(100943,154286,530e3),
 245139:(28319,0,242e3),245143:(172222,0,0),245145:(117140,0,0),245146:(178794,180103,1012e3),245190:(92960,0,0),245855:(163490,153689,1268e3),250478:(104463,480000,808e3)}
SC={250478:.35}
mult=lambda k:1.07**max(min(k,10)-1,0)*1.1**max(k-10,0)
def lib(ref=None,name='tree'):
    d=f'/tmp/i1903rt/pl/h/{name}'; os.makedirs(d,exist_ok=True)
    for h in('BotGatherCasts.h','BotEnrageRules.h','BotGatherProjection.h'):
        src=subprocess.run(['git','-C',TREE,'show',f'{ref}:src/server/game/Bots/{h}'],capture_output=True,text=True,check=True).stdout if ref else open(f'{TREE}/src/server/game/Bots/{h}').read()
        if h=='BotGatherProjection.h':
            a='bool const a = StruckFirst(target, lethal), b = StruckFirst(other, lethal);'; assert a in src
            src=src.replace(a,'if (ORDER) { int const x = Rank(target.Entry), y = Rank(other.Entry); return x != y ? x > y : target.Health > other.Health; }\n        '+a)
            src=src.replace('    /// Whether \\a target is struck before','    inline int ORDER = 0; inline int Rank(uint32 e) { return ORDER == 1 ? (e == 245143 ? 9 : e == 245146 ? 8 : e == 245139 ? 7 : 0) : (e == 245146 ? 9 : e == 245139 ? 8 : 0); }\n    /// Whether \\a target is struck before',1); assert 'ORDER = 0' in src
        open(f'{d}/{h}','w').write(src)
    open(f'{d}/Define.h','w').write('#include <cstdint>\ntypedef uint32_t uint32; typedef uint64_t uint64; typedef uint8_t uint8; typedef int32_t int32;\n')
    subprocess.run(['g++','-std=c++20','-O2','-shared','-fPIC','-fno-gnu-unique',f'-I{d}','/tmp/i1903rt/pl/h/project.cpp','-o',f'{d}/p.so'],check=True)
    L=ctypes.CDLL(f'{d}/p.so'); L.project.restype=D; L.until.argtypes=[D]; L.scatter.argtypes=[ctypes.c_int,D]
    L.running.argtypes=[ctypes.c_int,ctypes.c_int,ctypes.POINTER(D),D]
    for e,v in SC.items(): L.scatter(e,v)
    return L
def arr(v): return (D*len(v))(*v)
def _q():
    for s in ('rg','qz','qr'):
        for P in mj.load('/tmp/i1903rm/'+s):
            P['s']=s+P['s']; yield P
Q=_q()
def facts():
    f='/tmp/i1903rm/facts.pkl'
    if os.path.exists(f): return pickle.load(open(f,'rb'))
    H=C.defaultdict(list); MH={}; SP={}; DEC={}; DM={}
    LV={}; MEM={}
    for P in Q:
        LV[P['s']]=P['lv']; MEM[P['s']]=P['mem']
        tot=C.Counter();ent={};dead=set(); ser=C.defaultdict(list)
        for e in P['ev']:
            d=e[4]
            if e[2]=='damage' and e[3]=='done' and d.get('target_entry'):
                g=d['target_guid'];tot[g]+=d['amount'];ent[g]=d['target_entry'];ser[g].append((e[0],d['amount']))
                if d.get('killed'): dead.add(g)
            if e[2]=='damage' and e[3]=='taken' and d.get('max_hp'): MH.setdefault((P['s'],P['mem'][e[1]]),[]).append(d['max_hp'])
            if e[2]=='pull' and e[3]=='engaged' and d.get('spawn_id'): SP[P['s'],d['guid']]=(d['spawn_id'],d['entry'],e[0])
        DM[P['s']]=(dict(ser),ent,dead)
        for g in dead: H[P['lv'],ent[g]].append(tot[g])
        DEC[P['s']]=[(e[0],e[4]) for e in P['ev'] if e[2]=='pull' and e[3]=='capacity' and e[4].get('result')=='decide']
    r=dict(HP={k:S.median(v) for k,v in H.items()},MH={k:S.median(v) for k,v in MH.items()},SP=SP,DEC=DEC,DM=DM,LV=LV,MEM=MEM)
    pickle.dump(r,open(f,'wb'),-1); return r
F=facts()
def hp(e,lv):
    v=F['HP'].get((lv,e)); 
    if v: return v
    o=44-lv; return F['HP'][o,e]*mult(lv)/mult(o)
def T(lv,e,arrive=0.,beside=0.,health=None,pack=1,seed=None):
    k=mult(lv)/mult(24); t,o,s=(seed or SEED).get(e,(0,0,0)); return [health or hp(e,lv),e,t*k,o*k,s*k,arrive,beside,0.,pack]
def project(L,party,d,targets,draw,burst=None,lust=False,pools=None,until=0.):
    """d: a decide row (its model). returns chance, tank deaths, others deaths, kill s, survival, meets"""
    lv=F['LV'][party]; L.until(until); z=arr([0.]); L.running(0,0,z,0.)
    p=[draw,d['d1'],d['aoe_exp'],float(lust),.5,d['burst_ready'] if burst is None else burst,d['party_heal'],mult(lv)/mult(24),5.,d['tank_reach_slope']]
    b=[]
    for m in ('Blood','Holy','Arms','Elemental','Subtlety'):
        q=F['MH'][party,m]; now=q*(pools or {}).get(m,1.)
        b+=[1.,now,q,d['tank_reach'],1.,d['tank_heal_taken'],d['tank_heal_dealt'],d['tank_heal_health'],d['tank_spread']] if m=='Blood' else [0.,now,q,d['other_reach']/4,d['other_own'],0,0,0,d['other_spread']]
    o=(D*8)(); x=L.project(len(targets),arr([y for t in targets for y in t]),5,arr(b),arr(p),o)
    return dict(x=x,tank=o[0],oth=o[1],kill=o[2],surv=o[3],meets=bool(o[7]))
ROUTE={}
for l in open('/home/accoleon/wowmidnight/dungeon_guides/den-of-nalorakk.guide'):
    m=re.match(r'route keystone/(\w+) (\d+) spawn ([\d,]+)',l)
    if m: ROUTE.setdefault(m[1],{})[int(m[2])]=[int(x) for x in m[3].split(',')]
ENT={sp:e for (s,g),(sp,e,t) in F['SP'].items()}
