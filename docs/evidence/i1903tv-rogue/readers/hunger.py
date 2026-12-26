"""hunger.py DB...: per key staged before The Hoardmonger: first and last blow on a Spirit of Hunger 245855, who struck it first, and the creatures struck in the boss's first 10 s."""
from ourrogue import *
for db in sys.argv[1:]:
    d=sqlite3.connect(f'file:{db}?mode=ro',uri=True);rn=d.execute('select max(run_id) from keystone_run').fetchone()[0]
    for S in oload(db):
        t0=next((t for t,n in oanchors(S) if n=='The Hoardmonger'),None)
        if t0 is None or t0>250: continue
        h=[x for x in S['dmg'] if x[3]==245855 and x[0]<t0+5]
        dt=[(t-S['start'])/1000 for (t,) in d.execute("select t from damage_taken where run_id=? and guid in(%s) and source in(select id from unit where entry=245855) and t between ? and ? order by t limit 1"%','.join(map(str,S['mem'])),(rn,S['start'],S['start']+t0*1000))]
        e=[(round((t-S['start'])/1000,1),g) for t,g in d.execute("select t,payload from event_row where run_id=? and instance_id=? and type='engaged' and payload like '%245855%' order by t limit 1",(rn,S['inst']))]
        print(os.path.basename(db),S['run'],'boss %.0f'%t0,'| Spirit of Hunger',(round(h[0][0],1),S['mem'][h[0][1]][0],h[0][4],round(h[-1][0],1)) if h else 'not fought','its first hit',dt,e,'| creatures struck',len({x[2] for x in S['dmg'] if 0<=x[0]-t0<10}))
