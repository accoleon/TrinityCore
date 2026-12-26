"""retail_walk.py: the logs in which the patrolling Spirit of Hunger 11000565 is never fought: how near its walk the five come during the second gather, how many of the
patrol's possible phases stay out of 16.5 yd of every member, whether the tank stands still before it walks past, and where summons are put down. Cached pages only."""
import json,sys,glob,os,bisect,pathlib,multiprocessing as mp
from logs import *
SUM={5394:'Healing Stream',108280:'Healing Tide',1267068:'Stormstream',55342:'Mirror Image',192058:'Capacitor',98008:'Spirit Link',444995:'Surging',192077:'Wind Rush',16191:'Mana Tide',192222:'Liquid Magma',383013:'Poison Cleansing',8143:'Tremor',123904:'Xuen',322118:'Yulon',325197:'Chiji',198103:'Earth Elemental',46584:'Raise Dead',42650:'Army',49206:'Gargoyle',205180:'Darkglare',34433:'Shadowfiend',200174:'Mindbender',451235:'Voidwraith',132578:'Niuzao',1122:'Infernal',265187:'Demonic Tyrant'}
NODES=PATH[24585501]; V=2.5; REACH=16.5; LO,HI=60.0,300.0
def track():
    """places of the patrol at each half second of its round"""
    out=[]; n=len(NODES)
    for i in range(n):
        a,b=NODES[i],NODES[(i+1)%n]
        out+= [(a[0],a[1])]*int(a[3]/500)
        d=math.hypot(b[0]-a[0],b[1]-a[1]); k=max(1,int(round(d/V*2)))
        out+=[(a[0]+(b[0]-a[0])*j/k,a[1]+(b[1]-a[1])*j/k) for j in range(k)]
    return out
TR=track(); PXY=[(p[0],p[1]) for p in NODES]
def pathyd(x,y):
    return min(math.hypot(x-q[0],y-q[1]) for q in TR)
def look(run):
    try:
        MC=mc(); r=MC.resolve_ref(run,MC.WclCache(pathlib.Path(CACHE))); P=r.players(); own=r.owner(); pos=r.positions()
        actors,ab=r.master(); spirit=[]
        for dt,h in (('DamageDone','Friendlies'),('DamageTaken','Friendlies')):
            for e in r.events(dt,h,check=False):
                for i in (e.get('sourceID'),e.get('targetID')):
                    if i in actors and actors[i].get('gameID')==245855: spirit.append(round(r.fs(e['timestamp']),1))
        casts=[]
        for e in r.events('Casts','Friendlies',check=False):
            if e['type']=='cast' and e.get('abilityGameID') in SUM and e.get('sourceID') in P: casts.append((round(r.fs(e['timestamp']),1),e['sourceID'],SUM[e['abilityGameID']]))
        mem={str(m):[(q[0],q[2],-q[1]) for q in pos.get(f'{m}.0',[])] for m in P}
        return dict(run=run,level=r.record.get('mythic_level'),spec={str(m):P[m]['spec'] for m in P},mem=mem,casts=casts,spirit=spirit)
    except BaseException as e: return dict(run=run,error=f'{type(e).__name__}: {e}')
def at(T,t,tol=3):
    i=bisect.bisect_left(T,(t,))
    if i==0 or i>=len(T): return None
    a,b=T[i-1],T[i]
    if b[0]-a[0]>2*tol: return None
    f=(t-a[0])/(b[0]-a[0]) if b[0]>a[0] else 0
    return a[1]+(b[1]-a[1])*f,a[2]+(b[2]-a[2])*f
if __name__=='__main__':
    runs=sorted(os.path.basename(f)[:-5] for f in glob.glob('/home/accoleon/wowmidnight/docs/reference/mplus/den-of-nalorakk/*.json'))
    with mp.Pool(8) as p: L=p.map(look,runs,chunksize=1)
    json.dump(L,open(W+'/retail_walk.json','w'))
