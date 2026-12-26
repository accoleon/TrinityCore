"""pass.py: the logs' way from the snow field to the ridge: Shroud of Concealment casts within 90 s before the first ridge blow, Stampeding Roar and the like, each member's nearest approach to the avoided pack's three spawns and when, and the tank's places."""
import base,json,math,collections as C,sys
P={'66':(4509.5,-5476.5),'67':(4512.5,-5488.5),'68':(4502.05,-5487.26)}
L=json.load(open('logs.json'));m=base.MC();cache=m.WclCache(__import__('pathlib').Path('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs'))
out={}
for run in L:
    S=base.log(run);o=S['from'];r=m.resolve_ref(run,cache);A,ab=r.master();pl=r.players()
    ev=lambda d,h,a,b:r.events(d,h,a,b,check=False)
    try: cs=[(r.fs(e['timestamp']),e['sourceID'],e['abilityGameID']) for e in ev('Casts','Friendlies',o-100,o+5) if e['type']=='cast' and e.get('sourceID') in pl]
    except Exception as x: print(run,'no casts',repr(x)[:100]);cs=[]
    pos={a:[(x[0],x[2],-x[1]) for x in v if o-100<=x[0]<=o+20] for q,v in r.positions().items() for a in [int(q.split('.')[0])] if a in pl}
    dl=[(r.fs(e['timestamp']),A.get(e.get('targetID'),{}).get('name'),e.get('targetInstance')) for e in ev('DamageDone','Friendlies',o-100,o+20) if e['type']=='damage' and e.get('targetID') not in pl]
    last=max((t for t,n,i in dl if t<o-1),default=None)
    sh=[(round(t-o,1),pl[g]['spec']) for t,g,s in cs if s==114018]
    ro=[(round(t-o,1),pl[g]['spec'],s) for t,g,s in cs if s in(77761,77764,106898,2983,1850,48265,190784,192063,58875,34477)]
    print('==',run,'ridge at',round(o),'last blow before',last and round(last-o,1),'Shroud',sh,'fast',ro[:10])
    for g,v in pos.items():
        w=[x for x in v if x[0]<=o+3]
        b=min(((math.dist(x[1:],p),round(x[0]-o),n,round(x[1]),round(x[2])) for x in w for n,p in P.items()),default=None)
        if b: print('   ',pl[g]['spec'],f'nearest {b[0]:.0f} yd at {b[1]} s to {b[2]} from ({b[3]},{b[4]}) samples {len(w)}')
        if pl[g]['role']=='tank': print('      tank',[(round(x[0]-o),round(x[1]),round(x[2])) for x in w if x[0]>o-45][::3])
