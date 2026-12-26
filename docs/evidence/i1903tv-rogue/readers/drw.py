"""drw.py DB: seconds from the ridge's stand of the Blood Death Knight's Dancing Rune Weapon casts and of its Vampiric Strikes in 0-20 s; what held the weapon in our keys."""
from ourrogue import *
for run in RUNS:
    r=ref(run);S=load(run)
    for t0,n in anchors(S):
        if n!='Ridge': continue
        v=sum(1 for d in S['dmg'] if d[1]==S['tank'] and d[4]==433895 and 0<=d[0]-t0<20)
        a=[round(d[0]-t0) for d in S['dmg'] if d[1]==S['tank'] and d[4]==433895 and d[5]>0 and -30<d[0]-t0<40]
        if a: print('log',run,'Vampiric Strike hits',v,'first and last in -30..40',a[0],a[-1])
d=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True);rn=d.execute('select max(run_id) from keystone_run').fetchone()[0]
for S in oload(sys.argv[1]):
    for t0,n in oanchors(S):
        if n!='Ridge': continue
        b=S['start']+t0*1000;q=lambda s:[(round((t-b)/1000,1),f,ty,p) for t,f,ty,p in d.execute(s,(rn,S['tank'],b-60000,b+60000))]
        c=[x[0] for x in q("select t,feature,type,payload from event_row where run_id=? and guid=? and t between ? and ? and type in('cast_verified','cast_unverified') and json_extract(payload,'$.spell')=49028 order by t")]
        o=C.OrderedDict()
        for t,f,ty,p in q("select t,feature,type,payload from event_row where run_id=? and guid=? and t between ? and ? and payload like '%49028%' and type not in('cast_verified','cast_unverified') order by t"):
            p=json.loads(p);k=(ty,str(p.get('gate') or p.get('state') or p.get('result') or p.get('what')),str(p.get('why') or p.get('reason') or p.get('held') or ''));o.setdefault(k,[]).append(t)
        print(S['run'],'casts',c,'| hits 0-20',sum(1 for x in S['dmg'] if x[1]==S['tank'] and x[4]==433895 and 0<=x[0]-t0<20),'|',[(k,v[0],v[-1],len(v)) for k,v in o.items()][:7])
