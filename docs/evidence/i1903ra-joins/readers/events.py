"""Unplanned joins as events under one rule for every set: a creature the route's own `pulling` names within 0.1 s of its start is planned, a
chain that names it afterwards is not. By stretch of the key. events.py NAME=JSON=ARCHIVE..."""
import sqlite3,sys,json,math,collections as C
for a in sys.argv[1:]:
    n,f,p=a.split('=',2); c=sqlite3.connect(f'file:{p}?mode=ro',uri=True); R=c.execute('select max(run_id) from keystone_run').fetchone()[0]; G=[]
    K=c.execute('select count(*) from keystone_run where run_id=?',(R,)).fetchone()[0]
    for r in json.load(open(f)):
        i,s=c.execute('select instance_id,started_ms from keystone_run where id=?',(r['key'],)).fetchone(); b=s+r['t']*1000
        if any(str(r['spawn']) in q for q, in c.execute("select payload from event_row where run_id=? and instance_id=? and feature='pull' and type='pull' and payload like '%pulling%' and t between ? and ?",(R,i,b-150,b+150))): continue
        for g in G:
            if g[0]['key']==r['key'] and abs(g[-1]['t']-r['t'])<1.6 and any(math.dist((r['x'],r['y']),(q['x'],q['y']))<25 for q in g): g.append(r); break
        else: G.append([r])
    S=C.Counter(('0-60','60-140','140-260','260-420')[(g[0]['t']>=60)+(g[0]['t']>=140)+(g[0]['t']>=260)] for g in G)
    print(n,'keys',K,'events',len(G),'creatures',sum(map(len,G)),'events a key %.2f creatures a key %.2f'%(len(G)/K,sum(map(len,G))/K),dict(S))
    for g in G:
        h=next((q['hit'] for q in g if q['hit']),None); m=min((q['near'][0] for q in g if q['near']),default=None)
        print('   k%d %.0f s'%(g[0]['key'],g[0]['t']),'+'.join(q['name'].split()[-1]+str(q['spawn'])[-3:] for q in g),'first hit',(h['spell'],h['src'],h['by'],h['dt']) if h else None,'nearest',m and (m[0],m[2],m[4]),'deaths',max(len(q['deaths']) for q in g))
