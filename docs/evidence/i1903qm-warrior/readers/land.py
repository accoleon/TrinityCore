from lib import *
# seconds from a volley's first sight (cast_left known) to its hits, and in the logs from cast end to hit
X=[]
for p in OURS:
  for d,rn,i,st,en,m in keys(p):
    H=[t for t, in d.execute('select t from damage_taken where run_id=? and instance_id=? and spell=1247030 and t>? order by t',(rn,i,st))]
    for h in H:
        r=d.execute("select t,payload from event_row where run_id=? and instance_id=? and type='hazard' and payload like '%1247030%' and payload like '%\"ground\"%' and t between ? and ? order by t desc",(rn,i,h-3600,h)).fetchall()
        X+= [(p,i,round((h-st)/1000,1),round((t-h)/1000,2),json.loads(pl).get('cast_left_ms')) for t,pl in r]
print(X)
# strike_hold rows of the volley: predicted landing, and when it was released
for p in OURS[-1:]:
  for d,rn,i,st,en,m in keys(p):
    c=C.Counter()
    for t,pl in d.execute("select t,payload from event_row where run_id=? and instance_id=? and type='hazard' and payload like '%strike_%' and t>?",(rn,i,st)):
        j=json.loads(pl); c[(j['what'],j.get('spell_id'))]+=1
    print(p,i,c)
for L in ('27648502','26968381','23320902'):
    r=mc.resolve_ref(L,cache)
    c=[(round(r.fs(e['timestamp']),2),e['type']) for e in r.events('Casts','Enemies',check=False) if e['abilityGameID'] in(1246986,1247030,1247028)]; print(L,c[:12],[(round(r.fs(e['timestamp']),2)) for e in r.events('DamageTaken','Friendlies',check=False) if e['abilityGameID']==1247030])
