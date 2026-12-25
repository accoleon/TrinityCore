"""10 s bins, log then our three keys: tank health low, incoming to the tank, its healing by source, swings avoided, dealt, Shield of the Righteous, Consecration, Avenger's Shield, Word of Glory casts."""
import collections,sqlite3
src=open('/tmp/nh/logs.py').read().split('def log(r)')[0]; exec(src)
B=10; N=13
x=ref('27677950'); t=x.by_role('tank')[0]; h=x.by_role('healer')[0]; f=lambda e:x.fs(e['timestamp'])
ev=lambda d,h='Friendlies':x.events(d,h,0,130,check=False)
def bins(rows): 
    o=[0]*N
    for s,v in rows:
        if 0<=s<B*N: o[int(s//B)]+=v
    return o
def show(n,o,d=1): print(f'  {n:34s}',' '.join(f'{v/d:6.0f}' for v in o))
own=x.owner() if callable(x.owner) else x.owner
D=ev('DamageDone'); H=ev('Healing'); T=[e for e in ev('DamageTaken') if e.get('targetID')==t]; C=[e for e in ev('Casts') if e['type']=='cast']
print('log'); show('dealt k/s',bins((f(e),e.get('amount',0)+e.get('absorbed',0)) for e in D),B*1e3)
show('tank incoming k/s',bins((f(e),e.get('amount',0)+e.get('absorbed',0)) for e in T),B*1e3)
show('tank own heal k/s',bins((f(e),e.get('amount',0)) for e in H if e.get('targetID')==t and e.get('sourceID')==t),B*1e3)
show('others heal on tank k/s',bins((f(e),e.get('amount',0)) for e in H if e.get('targetID')==t and e.get('sourceID')!=t and e['type']=='heal'),B*1e3)
hp=[(f(e),100*e['hitPoints']/e['maxHitPoints']) for e in T+C+H if e.get('maxHitPoints') and (e.get('resourceActor')==1 and e.get('sourceID')==t or e.get('resourceActor')==2 and e.get('targetID')==t)]
show('tank least health %',[min([v for s,v in hp if b*B<=s<(b+1)*B] or [0]) for b in range(N)])
SP={53600:'Shield of the Righteous',26573:'Consecration',31935:"Avenger's Shield",85673:'Word of Glory',31850:'Ardent Defender',86659:'Guardian',642:'Divine Shield',633:'Lay on Hands',31884:'Avenging Wrath',432459:'Holy Bulwark',432472:'Sacred Weapon',204019:'Blessed Hammer',387174:'Eye of Tyr',375576:'Divine Toll',275779:'Judgment'}
tc=collections.defaultdict(list)
for e in C:
    if e.get('sourceID')==t: tc[e['abilityGameID']].append(round(f(e)))
for s,l in sorted(tc.items(),key=lambda z:-len(z[1])): print('  ',s,SP.get(s,''),len(l),l[:45])
c=sqlite3.connect('file:%s?mode=ro'%sys.argv[1],uri=True); run=int(sys.argv[2])
print(c.execute("select type,payload from event_row where run_id=? and feature='rotation' and type like 'cast%' limit 1",(run,)).fetchall())
for k,i,s0 in c.execute("select id,instance_id,started_ms from keystone_run where run_id=? and route like '%27677950' order by instance_id",(run,)).fetchall():
    G=[g for g, in c.execute("select guid from keystone_member where keystone_run=?",(k,))]; tk=c.execute("select guid from keystone_member where keystone_run=? and role='tank'",(k,)).fetchone()[0]
    w=(run,i,s0,s0+B*N*1000); q=lambda sql,*a:[((r[0]-s0)/1000,r[1] or 0) for r in c.execute(sql,w+a)]
    print('ours',i); g=','.join(map(str,G))
    show('dealt k/s',bins(q(f"select t,amount from damage_done where run_id=? and instance_id=? and t between ? and ? and guid in ({g})")),B*1e3)
    show('tank incoming k/s',bins(q("select t,original from damage_taken where run_id=? and instance_id=? and t between ? and ? and guid=?",tk)),B*1e3)
    show('tank own heal k/s',bins(q("select t,effective from heal_done where run_id=? and instance_id=? and t between ? and ? and guid=? and target=guid",tk)),B*1e3)
    show('others heal on tank k/s',bins(q("select t,effective from heal_done where run_id=? and instance_id=? and t between ? and ? and guid<>? and target=?",tk,tk)),B*1e3)
    m=q("select t,100.0*hp/max_hp from member_sample where run_id=? and instance_id=? and t between ? and ? and guid=?",tk); show('tank least health %',[min([v for s,v in m if b*B<=s<(b+1)*B] or [0]) for b in range(N)])
    oc=collections.defaultdict(list)
    import json
    for tt,ty,p in c.execute("select t,type,payload from event_row where run_id=? and instance_id=? and t between ? and ? and guid=? and type in ('cast_verified','cast')",w+(tk,)):
        d=json.loads(p)
        if ty=='cast_verified': oc[d.get('spell')].append(round((tt-s0)/1000))
    for s,l in sorted(oc.items(),key=lambda z:-len(z[1])): print('  ',s,SP.get(s,''),len(l),l[:45])
