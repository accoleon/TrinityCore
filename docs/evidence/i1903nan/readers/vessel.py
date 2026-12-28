"""Each use of the Soulcoiler Ritual Vessel in Nanea's fight: seconds from the totems' cast begin V( and the first Flames."""
import sqlite3,sys,json
for f in sys.argv[1:]:
    d=sqlite3.connect(f'file:{f}?mode=ro',uri=True)
    ev=[json.loads(p)|{'t':t} for t,p in d.execute("select t,payload from event_row where feature='timeline' and type='enemy_cast_begin' and payload like '%\"spell\":1309925%'")]
    us=d.execute("select instance_id,t from event_row where feature='trinket' and type='used' and payload like '%1291894%'").fetchall()
    for n,(i,s0) in enumerate(d.execute('select instance_id,max(started_ms) from keystone_run group by 1 order by 1').fetchall()):
        V=[e['t'] for e in ev if e['instance_id']==i and e['t']>s0]
        u=[t for j,t in us if j==i and t>s0]
        print(f[:3],chr(97+n),'V(',[round((v-s0)/1000) for v in V],'used',[('%.1f'%((t-s0)/1000),['%+.1f'%((t-v)/1000) for v in V if -10<t-v<25000 and t-v>-10000]) for t in u if V and t>V[0]-120000])
