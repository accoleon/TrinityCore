# for every bellow and member: was an emptied absorb still standing (applied, absorbed its last, not removed)?
import sqlite3,sys,collections
tot=collections.Counter()
for S in sys.argv[1:]:
    c=sqlite3.connect(f'/tmp/px/{S}/ev.sqlite')
    for kid,run,inst,t0 in c.execute('select id,run_id,instance_id,started_ms from keystone_run').fetchall():
        for g,spec in c.execute('select guid,spec from keystone_member where keystone_run=?',(kid,)).fetchall():
            A=collections.defaultdict(list)
            for t,sp,w in c.execute('select t,spell,what from member_aura where guid=? and run_id=? order by t',(g,run)): A[sp].append((t,w))
            last=collections.defaultdict(list); 
            for t,x,rem in c.execute("select t,absorbs,health_removed from damage_taken where guid=? and run_id=? and absorbs<>'' order by t",(g,run)):
                for p in x.split(','):
                    if ':' in p:
                        sp,a=p.split(':'); last[int(sp)].append((t,int(a),rem))
            for sp,L in last.items():
                on=None
                for t,w in A.get(sp,[]):
                    if w in(0,1): on=t if on is None or w==0 else on
                    elif w==2 and on is not None:
                        use=[l for l in L if on<=l[0]<=t]
                        if use and use[-1][2]>0:   # damage passed it: it was empty
                            tot[(spec,sp,'n')]+=1; gap=t-use[-1][0]
                            if gap>1500: tot[(spec,sp,'ghost')]+=1; tot[(spec,sp,'s')]+=gap/1000
                        on=None
for (spec,sp,k),v in sorted(tot.items()):
    if k=='n' and v>=5: print(spec,sp,'emptied',v,'still up after 1.5 s',tot[(spec,sp,'ghost')],'for',round(tot[(spec,sp,'s')]/max(1,tot[(spec,sp,'ghost')]),1),'s each')
