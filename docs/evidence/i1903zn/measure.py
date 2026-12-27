"""measure.py DB: per key and gather (valley 16160, snow field 16220) the tank's and the healer's readings, and the deaths of the keys to 1000 s.
draw: the chain's first begin to its stand; stand: from there to the last dead of the creatures that began their fight in the draw.
long defensives: Icebound Fortitude 48792, Vampiric Blood 55233, Dancing Rune Weapon 81256. strikers: creatures that swung at the tank in the last 2 s."""
import sqlite3,sys,bisect,statistics as st
db=sqlite3.connect('file:%s?mode=ro'%sys.argv[1],uri=True)
q=lambda s,*a:db.execute(s,a).fetchall()
LONG=(48792,55233,81256)
keys=q('select instance_id,min(started_ms) from keystone_run group by 1 order by 1')
def med(v): return st.median(v) if v else float('nan')
for chain,name in ((16160,'valley'),(16220,'snow field')):
    print('== %s (chain %d)\nkey begin draw_s all_s | low_draw low_stand s<40 | s_9+_strikers uncovered | back%%(moving) | healer_med p90 max'%(name,chain))
    T=[]
    for i,s0 in keys:
        b=q("select min(t) from event_row where instance_id=? and type='chain' and feature='pull' and json_extract(payload,'$.chain')=? and json_extract(payload,'$.result')='begin' and t<?",i,chain,s0+1000000)[0][0]
        if not b: print(i,'none'); continue
        e=q("select min(t) from event_row where instance_id=? and type='chain' and feature='pull' and t>? and json_extract(payload,'$.trail') is not null",i,b)[0][0]
        if not e or e-b>200000: print(i,'no stand'); continue
        ends=[r[0] for r in q('select end_ms from creature_combat where instance_id=? and begin_ms between ? and ? and end_ms is not null',i,b-2000,e+1000)]
        z=max(ends) if ends else e+90000
        z=min(z,e+150000)
        who=dict(q('select distinct b.class,m.guid from member_sample m join bot b using(guid) where instance_id=? and t between ? and ? and b.class in (2,6)',i,b,b+5000))
        tk,hl=who[6],who[2]
        S=q('select t,hp*100.0/max_hp,x,y from member_sample where guid=? and t between ? and ? and max_hp>0 order by t',tk,b,z)
        low=lambda a,c:min([s[1] for s in S if a<=s[0]<c] or [float('nan')])
        sub=sum((S[k+1][0]-S[k][0]) for k in range(len(S)-1) if S[k][1]<40 and S[k+1][0]-S[k][0]<3000)/1000
        D=q("select t,source,outcome,front from damage_taken where guid=? and kind='melee' and t between ? and ? order by t",tk,b-2000,z)
        A=q('select t,spell,what,duration_ms from member_aura where guid=? and t between ? and ? and spell in (48792,55233,81256) order by t',tk,b-30000,z)
        spans=[];op={}
        for t,s,w,d in A:
            if w!=2: op.setdefault(s,t)
            elif s in op: spans.append((op.pop(s),t))
        spans+=[(t,t+10000) for t in op.values()]
        n9=un=0
        for t in range(b,z,500):
            c=len({d[1] for d in D if t-2000<d[0]<=t})
            if c>=9:
                n9+=.5; un+=.5*(not any(x<=t<y for x,y in spans))
        L=[d for d in D if d[2]=='normal' and d[0]<e]; back=100*sum(d[3]==0 for d in L)/max(1,len(L))
        H={t//500:(x,y) for t,x,y in q('select t,x,y from member_sample where guid=? and t between ? and ?',hl,b,e)}
        hd=sorted(((x-H[t//500][0])**2+(y-H[t//500][1])**2)**.5/100 for t,_,x,y in S if t<e and t//500 in H)
        r=((b-s0)/1000,(e-b)/1000,(z-b)/1000,low(b,e),low(e,z+1),sub,n9,un,back,med(hd),hd[int(len(hd)*.9)] if hd else 0,hd[-1] if hd else 0)
        T.append(r); print('%2d %5.0f %4.0f %4.0f | %3.0f %3.0f %5.1f | %5.1f %5.1f | %3.0f | %3.0f %3.0f %3.0f'%((i,)+r))
    if T: print('median '+' '.join('%.1f'%med([r[k] for r in T]) for k in range(12)),'\nsum uncovered %.0f of %.0f s, below 40 %.0f s'%(sum(r[7] for r in T),sum(r[6] for r in T),sum(r[5] for r in T)))
print('== deaths to 1000 s')
for i,s0 in keys:
    d=q("select (e.t-?)/1000,b.name from event_row e join bot b using(guid) where e.instance_id=? and feature='death' and type in ('died','death') and e.t between ? and ? order by e.t",s0,i,s0,s0+1000000)
    if d: print(i,len(d),' '.join('%d:%s'%x for x in d)[:300])
