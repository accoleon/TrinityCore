"""gone.py FILE.sqlite label...: the health of the effigy and of every Spirit of Hunger each second after the summon, and the target orders on both."""
from hunger import *
p=sys.argv[1];c=sqlite3.connect(p)
for K in keys(p):
    if K['label'].split()[1] not in sys.argv[2:]: continue
    e=[e for e in extra(K)[0] if e[0]>90 and (e[2] or 0)-e[0]>2][0];S=K['start'];KID=c.execute('select k.id from keystone_run k join keystone_member m on m.keystone_run=k.id where k.run_id=? and m.name like ?',(K['run'],'%'+K['label'].split()[1])).fetchone()[0];print('==',K['label'],round(e[0],1),'life',round(e[2]-e[0],1))
    for u,(en,*_) in K['unit'].items():
        if en not in(245567,245855): continue
        m=c.execute("select max(max_hp),min(begin_ms),max(end_ms) from creature_combat where run_id=? and unit=? and instance_id=(select instance_id from keystone_run where id=?)",(K['run'],u,KID)).fetchone()
        if not m[0] or not m[1] or (m[1]-S)/1000>e[2] or (m[2] or 9e18)<S+e[0]*1000: continue
        D=[((t-S)/1000-e[0],a) for t,a in c.execute("select t,amount from damage_done where run_id=? and target=? and instance_id=(select instance_id from keystone_run where id=?)",(K['run'],u,KID))]
        print('  ',en,u,'max',m[0],'left % at second',{z:round(100-100*sum(a for t,a in D if t<=z)/m[0]) for z in range(0,26,2)},'ends',m[2] and round((m[2]-S)/1000-e[0],1))
    for t,g,f,ty,d in K['ev']:
        if e[0]-1<=t<=e[2] and f=='controller' and ty=='order' and d.get('kind')=='target' and d.get('state') in('issued','landed','cancelled'): print('   ',round(t-e[0],1),SP.get(K['members'].get(g,(0,0))[1],''),d['state'],d.get('target'),d.get('role'),d.get('reason'))
