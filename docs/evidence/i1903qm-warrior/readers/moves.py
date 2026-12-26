from lib import *
import pickle
rows=[]
SRC=OURS if len(sys.argv)<2 else ('qm',)
for p in SRC:
    for d,rn,i,st,en,m in keys(p,path=sys.argv[1] if len(sys.argv)>1 else None):
        w=next((g for g,s,_,_ in m if s==71),None); tk=next(g for g,_,r,_ in m if r=='tank'); h=next(g for g,_,r,_ in m if r=='healer')
        tr={g:d.execute('select t,x/100.0,y/100.0,hp*100.0/max_hp from member_sample where run_id=? and guid=? and t between ? and ? order by t',(rn,g,st-3000,en)).fetchall() for g in(w,tk,h)}
        TT={g:[x[0] for x in v] for g,v in tr.items()}
        def at(g,t):
            v=tr[g]; k=bisect.bisect_left(TT[g],t); c=[x for x in v[max(0,k-1):k+1] if abs(x[0]-t)<1200]
            return min(c,key=lambda x:abs(x[0]-t)) if c else None
        dd=lambda a,b:math.hypot(a[1]-b[1],a[2]-b[2]) if a and b else None
        dead=[t for t, in d.execute('select t from damage_taken where run_id=? and guid=? and killed>0 and t>=? order by t',(rn,w,st))]
        for t,pl in d.execute("select t,payload from event_row where run_id=? and guid=? and type='move_ability' and t between ? and ? order by t",(rn,w,st,en)):
            j=json.loads(pl)
            if j.get('result')!='ok': continue
            n=j['name']; land=t+(1000 if n=='Heroic Leap' else 500); a,b=at(w,t-250),at(w,land+250)
            if not a or not b: continue
            foes=d.execute('select unit,x/100.0,y/100.0,target from creature_sample where run_id=? and instance_id=? and t between ? and ?',(rn,i,land-600,land+600)).fetchall()
            fd=sorted({u:math.hypot(x-b[1],y-b[2]) for u,x,y,_ in foes}.values())
            tk1=at(tk,land); 
            since=ahead=None; k=bisect.bisect_right(TT[tk],land)-1
            while k>=0 and dd(tr[tk][k],b)<=12: since=(land-TT[tk][k])/1000; k-=1
            if since is None:
                ah=[x[0] for x in tr[tk][bisect.bisect_left(TT[tk],land):] if x[0]<land+25000 and dd(x,b)<=12]
                if ah: ahead=(ah[0]-land)/1000
            woke=d.execute('select count(*) from creature_combat where run_id=? and instance_id=? and begin_ms between ? and ? and (begin_x-?)*(begin_x-?)+(begin_y-?)*(begin_y-?)<225',(rn,i,t+300,land+2500,b[1],b[1],b[2],b[2])).fetchone()[0]
            lost=d.execute('select sum(health_removed)*100.0/max(max_hp) from damage_taken where run_id=? and guid=? and t between ? and ?',(rn,w,land,land+5000)).fetchone()[0] or 0
            melee=d.execute('select sum(health_removed)*100.0/max(max_hp) from damage_taken where run_id=? and guid=? and spell=0 and t between ? and ?',(rn,w,land-200,land+5000)).fetchone()[0] or 0
            rows.append(dict(p=p,i=i,t=round((t-st)/1000,1),n=n,why=j['why'],len=dd(a,b),tank0=dd(a,at(tk,t)),tank=dd(b,tk1),heal=dd(b,at(h,land)),n8=sum(x<=8 for x in fd),near=fd[0] if fd else None,since=since,ahead=ahead,woke=woke,lost=lost,melee=melee,died=any(land-300<=x<=land+5000 for x in dead)))
pickle.dump(rows,open('ourmoves.pkl' if len(SRC)>1 else 'qmmoves.pkl','wb'))
K=len({(r['p'],r['i']) for r in rows}); print('keys',K)
def line(tag,R):
    g=lambda k:[x[k] for x in R if x[k] is not None]
    if not R: return
    print(f"{tag:32} n {len(R):4} per key {len(R)/K:4.1f} | len {med(g('len'))} | tank med {med(g('tank'))} p90 {q(g('tank'),.9)} >20: {100*sum(x>20 for x in g('tank'))/len(R):.0f}% | healer med {med(g('heal'))} p90 {q(g('heal'),.9)} >40: {sum(x>40 for x in g('heal'))} | tank there first {100*len(g('since'))/len(R):.0f}% (since {med(g('since'))}) later {100*len(g('ahead'))/len(R):.0f}% ({med(g('ahead'))}) never {100*(len(R)-len(g('since'))-len(g('ahead')))/len(R):.0f}% | foes8 {S.mean(g('n8')):.1f} | woke {sum(x>0 for x in g('woke'))} | lost5s med {med(g('lost'))} p90 {q(g('lost'),.9)} | melee>20%: {sum(x>20 for x in g('melee'))} | died {sum(g('died'))}")
for n in('Heroic Leap','Charge'):
    R=[r for r in rows if r['n']==n]; line(n,R)
    for y,_ in C.Counter(r['why'] for r in R).most_common(): line('  '+y,[r for r in R if r['why']==y])
R=[r for r in rows if r['n']=='Heroic Leap' and r['why'] in('chase','move','thrown')]
for lab,f in(('tank<=15',lambda r:r['tank']<=15),('tank 15-20',lambda r:15<r['tank']<=20),('tank 20-30',lambda r:20<r['tank']<=30),('tank>30',lambda r:r['tank']>30),('healer>40',lambda r:(r['heal'] or 0)>40)): line('to victim '+lab,[r for r in R if r['tank'] is not None and f(r)])
R=[r for r in rows if r['n']=='Charge']
for lab,f in(('tank<=15',lambda r:r['tank']<=15),('tank 15-20',lambda r:15<r['tank']<=20),('tank 20-30',lambda r:20<r['tank']<=30),('tank>30',lambda r:r['tank']>30)): line('charge '+lab,[r for r in R if r['tank'] is not None and f(r)])
