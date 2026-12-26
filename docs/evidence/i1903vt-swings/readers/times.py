"""times.py ARCHIVE[=ROUND,...]...: seconds from the first to the last blow on the snow field's first two Matriarchs, and Sentinel of Winter's health 60 s after the first blow; route log-22980036's parties (letters a to g of a round) and the others apart."""
import sys,sqlite3,statistics as st
for arg in sys.argv[1:]:
    a,_,rs=arg.partition('='); c=sqlite3.connect(f'file:{a}?mode=ro',uri=True); u=dict(c.execute('select id,entry from unit')); I=lambda e:','.join(str(i) for i,x in u.items() if x==e) or '0'
    K=[]; H=[]
    for kid,s in c.execute('select id,started_ms from keystone_run').fetchall():
        m=dict(c.execute('select guid,name from keystone_member where keystone_run=?',(kid,)))
        if not m: continue
        n=next(iter(m.values()))
        if rs and n[-3:-1] not in rs.split(','): continue
        gs=','.join(map(str,m)); r='blood' if rs and n[-1]>'g' else ('23351536' if 'uz' in a and n[-2]=='w' else 'log')
        he=c.execute(f'select max(t) from damage_done where guid in ({gs}) and target in ({I(241812)}) and t>?',(s,)).fetchone()[0] or s
        q=c.execute(f'select min(t) a,max(t),max(flags&1) from damage_done where guid in ({gs}) and target in ({I(241808)}) and t>? group by target order by a limit 2',(he+1000,)).fetchall()
        z=c.execute(f'select min(t) from damage_done where guid in ({gs}) and target in ({I(244100)}) and t>?',(s,)).fetchone()[0]
        if len(q)==2 and all(x[2] for x in q): K.append((r,(max(x[1] for x in q)-q[0][0])/1000))
        if z:
            h=c.execute(f'select hp,max_hp,t from creature_sample where unit in ({I(244100)}) and instance_id=(select instance_id from keystone_run where id=?) and t between ? and ? order by t desc limit 1',(kid,z+52000,z+60000)).fetchone()
            if h: H.append((r,100*h[0]/h[1]))
    for nm,v in (('pack s',K),('Sentinel health at 60 s',H)):
        for r in sorted({x for x,_ in v}): w=sorted(y for x,y in v if x==r); print(a.split('/')[-1],rs,nm,r,'n',len(w),'median %.1f'%st.median(w),'range %.1f to %.1f'%(w[0],w[-1]))
