"""tomb.py: the first Glacial Tomb of the ridge's stand: seconds from the tank's stand and each member's distance to the tank then, logs and ours; the Rogue's distance to the tank at -4, -2, 0, 2, 4."""
from ourrogue import *
T1=pickle
def one(label,S,t0,tomb):
    P=lambda a,q:near(S['pos'][a],q);ds=lambda a,q:(lambda x,y:round(math.dist(x[1:],y[1:])) if x and y else None)(P(a,q),P(S['tank'],q))
    M=[a for a in S['pos'] if a!=S['tank']]
    print(f"{label:14} tomb at {None if tomb is None else round(tomb-t0,1)} | Rogue-tank at -6/-4/-2/0/2/4: {'/'.join(str(ds(S['g'],t0+q)) for q in(-6,-4,-2,0,2,4))} | at the tomb Rogue {ds(S['g'],tomb) if tomb else None} all {sorted(ds(a,tomb) for a in M if ds(a,tomb) is not None) if tomb else None}")
for run in RUNS:
    S=load(run);t0=next((t for t,n in anchors(S) if n=='Ridge'),None)
    if t0 is None: continue
    r=ref(run);A=r.master()[0]
    tb=[r.fs(e['timestamp']) for e in r.events('Casts','Enemies',t0-10,t0+40,check=False) if e['type']=='cast' and e['abilityGameID']==1241463]
    one('log '+run,S,t0,next((x for x in tb if x>t0-6),None))
for a in sys.argv[1:]:
    nm_,db=a.split('=');d=sqlite3.connect(f'file:{db}?mode=ro',uri=True)
    for S in oload(db):
        t0=next((t for t,n in oanchors(S) if n=='Ridge'),None)
        if t0 is None: continue
        tb=[(t-S['start'])/1000 for t, in d.execute('select min(c.t) from creature_sample c join unit u on u.id=c.unit where c.instance_id=? and u.entry=246591 and c.t>? group by c.unit order by 1',(S['inst'],S['start']+(t0-6)*1000))]
        one(nm_+' '+S['run'],S,t0,tb[0] if tb and tb[0]<t0+40 else None)
