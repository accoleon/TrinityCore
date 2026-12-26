# bear.py <archive.sqlite>:<run>...: the share of the hits the Guardian took outside Bear Form 5487, and how often the guard plan refused that form
import sqlite3,sys
for a in sys.argv[1:]:
    f,r=a.rsplit(':',1); d=sqlite3.connect(f'file:{f}?mode=ro',uri=True); n=o=k=x=0
    for g,st in d.execute('select m.guid,k.started_ms from keystone_member m join keystone_run k on k.id=m.keystone_run where k.run_id=? and m.spec=104',(r,)).fetchall():
        for au,kl in d.execute('select taken_auras,killed from damage_taken where run_id=? and guid=? and t>? and taken_auras is not null',(r,g,st)): n+=1; u='5487:' not in au; o+=u; k+=bool(kl); x+=bool(kl and u)
        k_=d.execute("select count(*) from event_row where run_id=? and guid=? and type='cast' and payload like '%guard_plan%\"5487\"%'",(r,g)).fetchone()[0]; print(f.split('/')[-1],'guid',g,'Bear Form refused',k_)
    print('  hits',n,'outside the form',o,f'{o/n:.1%}','killing hits',k,'outside the form',x)
