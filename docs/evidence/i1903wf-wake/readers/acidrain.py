"""acidrain.py ARCHIVE...: every first blow of Acid Rain 378597 on a creature nobody had pulled (`pull.area_hit`), with the healer's Chain Heal 1064, Healing Wave 77472 and rain pulses 73921 of the 4 s before
(seconds, spell, the healer's place) and its Surging Totem or Healing Rain casts of the 25 s before."""
import sqlite3,json,sys
for db in sys.argv[1:]:
  c=sqlite3.connect(f'file:{db}?mode=ro',uri=True)
  for t,g,p in c.execute("select t,guid,payload from event_row where type='area_hit' and payload like '%378597%'").fetchall():
    q=json.loads(p); run,st,lab=c.execute("select k.run_id,k.started_ms,m.name from keystone_run k join keystone_member m on m.keystone_run=k.id where m.guid=? order by started_ms desc",(g,)).fetchone()
    print(db,lab,(t-st)/1000,q['target'],q['caster_yd'],q['radius'])
    print('   heals',[( (a-st)/1000,s,round(x),round(y)) for a,s,x,y in c.execute("select distinct t,spell,x/100.,y/100. from heal_done where guid=? and t between ? and ? and spell in (73921,1064,77472)",(g,t-4000,t))])
    print('   casts',[((a-st)/1000,json.loads(p2).get('spell')) for a,p2 in c.execute("select t,payload from event_row where guid=? and t between ? and ? and type in('cast','cast_unverified') and (payload like '%444995%' or payload like '%73920%' or payload like '%108287%')",(g,t-25000,t))])
