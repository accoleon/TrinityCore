"""course.py DB: per key: every death (second, member, killer), the first and last blow on the ridge gather's creatures, and the nearest the tank came to the ridge's stand, and when."""
from ourrogue import *
d=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True);rn=d.execute('select max(run_id) from keystone_run').fetchone()[0]
N={e:n for e,n in d.execute('select entry,name from unit')}
for S in oload(sys.argv[1]):
    hi=max((x[0] for x in S['pos'][S['tank']]),default=0)
    D=[]
    for t,g,p in d.execute("select t,guid,payload from event_row where run_id=? and instance_id=? and feature='death' and type='died' order by t",(rn,S['inst'])):
        if g in S['mem']: D.append(f"{(t-S['start'])/1000:.0f} {S['spec'][g].split('-')[-1] if S['spec'][g] else S['mem'][g][1]} {json.loads(p).get('killer_name')}")
    f={}
    for t,g,u,e,sp,am in S['dmg']:
        a=f.get(e);f[e]=(a[0] if a else t,t)
    a={N.get(e,e):(round(v[0]),round(v[1])) for e,v in f.items() if N.get(e) in('Avatar of Determination','The Winter Squall','Terra Rumbler','Glacial Revenant','Frigid Mauler','The Hoardmonger')}
    m=min((math.dist(x[1:],RIDGE),x[0]) for x in S['pos'][S['tank']])
    print(S['run'],'to second',round(hi),'| deaths',D,'|',a,'| nearest the stand %.0f yd at %.0f'%m)
