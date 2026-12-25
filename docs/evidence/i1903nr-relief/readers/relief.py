"""Every relief of a tank: second, tank, the projection, the answer and what became of it, health at the order and 5 s later (lowest between), creatures that
swing at the tank 3 s before and in the 4 s after, deaths and creatures woken within 15 s. python3 relief.py <archive> <run>"""
import sys,collections
from common import *
c=open_db(sys.argv[1]); run=int(sys.argv[2]); tally=collections.Counter()
for n,inst,s,rt,M in keys(c,run):
    tank=[g for g in M if M[g][2]=='tank'][0]; S=samples(c,run,M,s,s+300000)[tank]; F=falls(c,run,s,M,300)
    X=c.execute("select t,guid,type,payload from event_row where run_id=? and t between ? and ? and (type in('tank_relief','stop_cast','stop_dropped') or (type='stand' and payload like '%%relief%%')) and guid in (%s) order by t"%','.join(map(str,M)),(run,s,s+300000)).fetchall()
    for t,g,ty,p in X:
        if ty!='tank_relief': continue
        d=json.loads(p); hp=lambda q:(lambda r:round(r[3]) if r else None)(at(S,q))
        low=min([round(r[3]) for r in S if t<=r[0]<=t+5000],default=None)
        after=[(json.loads(q),y,tt) for tt,_,y,q in X if t<=tt<=t+7000 and y!='tank_relief']
        w=[]
        for q,y,tt in after:
            if y=='stand': w.append('%s@%.1f'%(q['result'],(tt-t)/1000)+(' %.0f yd'%q['spot_yd'] if q['result']=='relief_run' else ''))
            elif q.get('relief'): w.append('%s %s@%.1f'%(y,q.get('why'),(tt-t)/1000))
        sw=lambda a,b:len({r[0] for r in c.execute("select source from damage_taken where run_id=? and guid=? and t between ? and ? and (spell is null or spell in(0,1))",(run,tank,t+a,t+b))})
        hits=lambda a,b:sum(r[0] or 0 for r in c.execute("select health_removed from damage_taken where run_id=? and guid=? and t between ? and ?",(run,tank,t+a,t+b)))
        mx=(c.execute("select max(max_hp) from damage_taken where run_id=? and guid=?",(run,tank)).fetchone()[0] or 1)
        dd=['%s +%.0f'%(M[x][0],(f-t)/1000) for f,x,_ in F if t<=f<=t+15000]
        wk=[r for r in c.execute("select u.name,q.begin_ms from creature_combat q join unit u on u.id=q.unit where q.run_id=? and q.instance_id=? and q.begin_ms between ? and ? and u.entry not in(245567,254923,254924)",(run,inst,t,t+15000))]
        o=w[0].split('@')[0].split(' ')[0] if w else 'nothing'; tally[(d['answer'],d['spell'],o)]+=1
        print(f"{rt:12} {n} {(t-s)/1000:6.1f} {M[tank][0]:12} {d['answer']:4} {spell(d['spell']) if d['spell'] else '':14} covers {d['covers']:2}/{d['attackers']:2} | hp {d['now_pct']:.0f} loss {d['loss_pct']:.0f} stagger {d['stagger_pct']:.0f} heal/s {d['heal_pct_sec']:.0f} projected {d['ahead_pct']:.0f} | hp 5 s later {hp(t+5000)} lowest {low} | swingers {sw(-3000,0)}>{sw(1000,4000)} lost/s {hits(-3000,0)/mx/.03:.0f}>{hits(1000,4000)/mx/.03:.0f} % | {'; '.join(w) or 'nothing'} | deaths {dd or '-'} | woken {len(wk)}{[x[0] for x in wk][:4] if wk else ''}")
print(); [print(v,k) for k,v in sorted(tally.items(),key=str)]
