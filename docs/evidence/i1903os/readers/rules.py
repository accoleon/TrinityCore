"""The changed rules by key: rules.py DB RUN SERVER.LOG
Creatures woken by a thrown member, circles that ended empty and the immunity's holds, two drops that overlap, jumps refused for another creature's reach and
touches after a jump, Harsh Winter ticks after its caster's death."""
import json,math,re,sqlite3,sys
from collections import Counter,defaultdict
db,run,log=sys.argv[1],int(sys.argv[2]),sys.argv[3]; c=sqlite3.connect(f'file:{db}?mode=ro',uri=True)
circ=Counter(); empty=Counter(); touch=Counter()
for l in open(log,errors='replace'):
    if q:=re.search(r'Sentinel of Winter \S+ instance (\d+): Rimeshatter at \S+ \S+ ends with (\d+) players',l): circ[int(q[1])]+=1; empty[int(q[1])]+=q[2]=='0'
    if q:=re.search(r' i(\d+) Echo of Nalorakk .*Spectral Slash 1255577 on (\w+)',l): touch[int(q[1])]+=1
tot=Counter()
for k,i,s,rt in c.execute('select id,instance_id,started_ms,route from keystone_run where run_id=? order by route,id',(run,)).fetchall():
    M={g:(n,sp) for g,n,sp in c.execute('select guid,name,spec from keystone_member where keystone_run=?',(k,))}; suf=next(iter(M.values()))[0][-2:]
    what=Counter(); shells=[]; bellow=[]
    for t,g,ty,p in c.execute("select t,guid,type,payload from event_row where run_id=? and instance_id=? and (payload like '%landing_reach%' or payload like '%lands_in_reach%' or payload like '%kept_for_soak%' or payload like '%\"thrown_to_resting\":true%' or payload like '%\"spell\":642,%')",(run,i)):
        for w in ('landing_reach','lands_in_reach','kept_for_soak','"thrown_to_resting":true'):
            if w in p: what[w.strip('"')]+=1
        if '"spell":642,' in p and ty in('cast_verified','cast_unverified'): shells.append(round((t-s)/1000))
    # a Spirit of Hunger that begins to fight while The Hoardmonger does
    hb=c.execute("select min(begin_ms),max(end_ms) from creature_combat cc join unit u on u.id=cc.unit where cc.run_id=? and cc.instance_id=? and u.name='The Hoardmonger'",(run,i)).fetchone()
    late=[(round((b-s)/1000),n) for b,n in c.execute("select begin_ms,u.name from creature_combat cc join unit u on u.id=cc.unit where cc.run_id=? and cc.instance_id=? and begin_ms between ? and ? and u.name not in ('The Hoardmonger','Starvation Effigy','Rotten Offering') order by 1",(run,i,(hb[0] or 0)+5000,(hb[1] or 0)-1000))] if hb[0] else []
    # drops of Nanea's Earthquake that overlap: a member hit by two within a tick
    sq=c.execute("select cc.end_ms from creature_combat cc join unit u on u.id=cc.unit where cc.run_id=? and cc.instance_id=? and u.name='The Winter Squall' and cc.end_hp=0 order by 1",(run,i)).fetchall()
    hw=[t for t, in c.execute('select t from damage_taken where run_id=? and instance_id=? and spell=1309964',(run,i))]; after=[t for t in hw if sq and t>sq[0][0]+1500]
    row=dict(circles=circ[i],empty=empty[i],touches=touch[i],hw_after=len(after),**what); tot.update({a:b for a,b in row.items()}); tot['keys']+=1
    print(suf,rt,row,'Divine Shield at',shells,'joined the Hoardmonger',late[:8])
print('total',dict(tot))
