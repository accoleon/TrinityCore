# Replay of the sure-death rule over the recorded releases (guard_spent rows): the member's own later damage rows and heals stand in for the
# timeline. certain = every spell hit that did land in the 2 s after (melee only at 60 % or less), before the spent spell's own reduction is known;
# heals = what landed on it in that time. Real rows know more than the timeline did: an upper bound for hits, exact for heals.
import sys,sqlite3,json,collections as C
SP={71:"Arms",262:"Ele",261:"Sub",250:"Blood",65:"Holy",268:"Brew",264:"Resto",103:"Feral",260:"Outl",104:"Guard",577:"Havoc",70:"Ret",251:"Frost"}
RED={118038:.3,48792:.3,61336:.5,22812:.2,108271:.4,403876:.4,498:.2,198589:.2,115203:.2,1241059:0,55233:0,5277:0,31224:0,97462:0}
tot=C.Counter()
for w in(2,3):
    db=sqlite3.connect(f'file:{sys.argv[w-1]}?mode=ro',uri=True)
    R=db.execute("select max(run_id) from keystone_run").fetchone()[0]; sp=dict(db.execute("select guid,spec from keystone_member"))
    c=C.Counter(); fell=[]
    for t,g,p in db.execute("select t,guid,payload from event_row where run_id=? and type='guard_spent'",(R,)).fetchall():
        d=json.loads(p)
        s=db.execute("select hp,max_hp from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1",(R,g,t)).fetchone()
        if not s: continue
        _,mx=s; hp=d['hp_pct']*mx/100; low=db.execute("select min(100.0*hp/max_hp) from member_sample where run_id=? and guid=? and t between ? and ?",(R,g,t,t+4000)).fetchone()[0] or 0
        ev=[]
        for tt,sl,h in db.execute("select t,spell,health_removed from damage_taken where run_id=? and guid=? and t>? and t<=?",(R,g,t,t+2000)):
            if sl or 100*hp/mx<=60: ev.append((tt,-h/(1-RED.get(d['spell'],0))))
        # the healing that landed: heal_done.target_hp marks the target only by its number; the samples' rise stands in
        x=hp;dies=False
        for tt,a in sorted(ev):
            x+=a
            if x<=0: dies=True
        party=d['spell'] in(98008,108280,97462,31821,633,6940,1022)
        k=('party' if party else 'own','still fires' if dies else 'kept now','fell<50' if low<50 else 'never<50')
        c[k]+=1
        if not dies and low<50:
            later=None
            for t2,h2 in db.execute("select t,hp from member_sample where run_id=? and guid=? and t>? and t<=? order by t",(R,g,t,t+4000)).fetchall():
                x=h2
                for tt,sl,h in db.execute("select t,spell,health_removed from damage_taken where run_id=? and guid=? and t>? and t<=? order by t",(R,g,t2,t2+2000)):
                    if sl or 100*h2/mx<=60: x-=h/(1-RED.get(d['spell'],0))
                if h2>0 and x<=0: later=t2-t; break
            fell.append((SP.get(sp.get(g)),d['spell'],round(d['hp_pct']),'low',round(low),'fires later at ms',later))
    print('wave',w,sum(c.values()),dict(c)); print('   kept now though it fell under 50:',fell)
