"""tankdrop.py DB RUN SFX,..: seconds of the draw (-45 to 0) in which the tank loses over half its health within 5 s, what struck it, what it had ready and what it cast."""
import sys; sys.path.insert(0,'rd')
from common import *
from names import N as DB2
db,run,sfx=sys.argv[1:4]; c=sqlite3.connect(f'file:{db}?mode=ro',uri=True); names={n:g for g,n in c.execute("select guid,name from bot")}
WALL={"Fortifying Brew":None,"Celestial Infusion":None,"Celestial Brew":None,"Purifying Brew":None,"Concentrated Silvermoon Health Potion":None,"Expel Harm":None,"Black Ox Brew":None,"Dampen Harm":None,"Diffuse Magic":None,"Astral Shift":None}
nm=lambda s: DB2(s) or str(s)
for s in sfx.split(','):
    g=names.get('Viadok'+s)
    st=[(t,json.loads(p)) for t,p in c.execute("select t,payload from event where run_id=? and guid=? and feature='pull' and type='chain' order by t",(run,g))]
    T=next((t for t,d in st if d['result']=='collapse_begin' and d['chain']==12),None) or next((t for t,d in st if d['result']=='stand' and d['chain']==12),None)
    dt=next((t for (t,) in c.execute("select t from event where run_id=? and guid=? and feature='death' and type='died' order by t",(run,g))),None)
    anchor=T or dt
    if not anchor: print(s,'no stand, no death'); continue
    H=[];X=[];cast=[]
    for t,f,y,p in c.execute("select t,feature,type,payload from event where run_id=? and guid=? and t between ? and ? order by t,id",(run,g,anchor-60000,anchor+500)):
        d=json.loads(p); q=(t-anchor)/1000
        if f=='damage' and y=='taken': H.append((q,100*d.get('hp',0)/max(1,d['max_hp']),100*d.get('health_removed',0)/d['max_hp'],nm(d['spell']) if d.get('spell') else 'melee',d.get('source')))
        elif f=='rotation' and y=='cast_verified' and nm(d['spell']) in WALL: cast.append((round(q,1),nm(d['spell'])))
        elif f=='consumable' and y=='used': cast.append((round(q,1),d['name']))
    w=None
    for i,(q,hp,l,_,_) in enumerate(H):
        L=sum(x[2] for x in H if q-5<x[0]<=q)
        if w is None or L>w[0]: w=(L,q,hp)
    if not w: continue
    b=C.Counter()
    for x in H:
        if w[1]-5<x[0]<=w[1]: b[(x[3],x[4])]+=x[2]
    lo=min(H,key=lambda x:x[1])
    print(s,'stand' if T else 'DIED in draw',f"worst 5 s: {w[0]:.0f}% ending {w[1]:.1f} at hp {w[2]:.0f}% | lowest {lo[1]:.0f}% at {lo[0]:.1f} |",[(k[0],k[1],round(v)) for k,v in b.most_common(5)],'| cast',cast)
