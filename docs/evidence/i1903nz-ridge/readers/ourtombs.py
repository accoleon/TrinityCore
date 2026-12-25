# our Glacial Tombs in the terms of logtombs.py: distance to the Avatar as the tomb lands, seconds until it is broken, hits of Pulverize, damage on the tombs a second. usage: ourtombs.py DB RUN [v]
import sys,sqlite3,json,collections as C,statistics as S
d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=int(sys.argv[2]); vb=len(sys.argv)>3
D=C.defaultdict(lambda:C.defaultdict(list)); G=C.defaultdict(list); H=C.Counter(); ORD=C.defaultdict(list); DPS=[]; miss=C.Counter()
MEL={71,72,73,250,251,252,259,260,261,263,255,268,269,66,70,103,104,577,581}
for inst,st,route in d.execute("select instance_id,started_ms,route from keystone_run where run_id=?",(run,)).fetchall():
    M={g:(n,'tank' if ro=='tank' else 'healer' if ro=='healer' else 'melee' if sp in MEL else 'ranged',sp) for g,n,ro,sp in d.execute("select m.guid,m.name,m.role,m.spec from keystone_member m join keystone_run k on k.id=m.keystone_run where k.run_id=? and k.instance_id=?",(run,inst))}
    ev=[(t,ty,json.loads(p)) for t,ty,p in d.execute("select t,type,payload from event_row where run_id=? and json_extract(payload,'$.instance_id')=? and type in('enemy_cast','enemy_cast_begin') and (payload like '%\"spell\":1241463%' or payload like '%\"spell\":1240280%') order by t",(run,inst))]
    tombs={}
    for u,t,x,y,hp,mx in d.execute("select unit,t,x,y,hp,max_hp from creature_sample c join unit u on u.id=c.unit where run_id=? and instance_id=? and u.entry=246591 order by t",(run,inst)): tombs.setdefault(u,[]).append((t,x/100,y/100,hp,mx))
    for t,ty,j in ev:
        if j['spell']!=1241463 or ty!='enemy_cast_begin': continue
        T=t+2000; b=next((a for a,b,q in ev if q['spell']==1240280 and b=='enemy_cast_begin' and q.get('caster')==j.get('caster') and T<a<T+9000),None)
        cx,cy=j['caster_x'],j['caster_y']
        if b: q=next(q for a,k,q in ev if a==b and q['spell']==1240280); cx,cy=q['caster_x'],q['caster_y']
        us=[u for u,s in tombs.items() if T-1500<s[0][0]<T+2500]; rows=[]
        P={g:d.execute("select x,y from member_sample where run_id=? and guid=? and t between ? and ? order by abs(t-?) limit 1",(run,g,T,T+2000,T+800)).fetchone() for g in M}
        # each tomb goes to one member, the nearest pairs first
        PAIR={}
        for y,g,u in sorted((((tombs[u][0][1]-p[0]/100)**2+(tombs[u][0][2]-p[1]/100)**2)**.5,g,u) for g,p in P.items() if p for u in us):
            if y<3 and g not in PAIR and u not in PAIR.values(): PAIR[g]=u
        for g,(n,ro,sp) in M.items():
            at=lambda k:(lambda r:None if not r else ((r[0]/100-cx)**2+(r[1]/100-cy)**2)**.5)(d.execute("select x,y from member_sample where run_id=? and guid=? and t between ? and ? order by abs(t-?) limit 1",(run,g,k-700,k+700,k)).fetchone())
            mine=PAIR.get(g)
            gone=None
            if mine: gone=(tombs[mine][-1][0]-T)/1000
            hit=b and d.execute("select 1 from damage_taken where run_id=? and guid=? and spell=1240280 and t between ? and ?",(run,g,b+3000,b+5500)).fetchone()
            a=at(T); rows.append((ro,n[:7],sp,a,gone,bool(hit),at(b+4000) if b else None))
        dm=d.execute(f"select sum(amount) from damage_done where run_id=? and instance_id=? and t between ? and ? and target in ({','.join(map(str,us)) or 0})",(run,inst,T,T+6000)).fetchone()[0] or 0
        DPS.append(dm/6e6)
        kind='pulverize' if b else 'none'
        for ro,n,sp,a,gone,hit,l in rows:
            if a is not None: D[kind,ro]['tomb'].append(a)
            if gone is not None: D[kind,ro]['gone'].append(gone)
            if l is not None: D[kind,ro]['land'].append(l)
            if b and gone is not None and a is not None: G['in' if a<13 else 'out',ro].append(gone); H['in' if a<13 else 'out',ro,'hit' if hit else 'free']+=1
        if vb and b: print(inst,round((T-st)/1000),'%.1fM/s'%(dm/6e6),'begin +%.1f'%((b-T)/1000),[(x[0],x[2],x[3] and round(x[3]),x[4],'HIT' if x[5] else '') for x in sorted(rows,key=lambda x:(x[4] is None,x[4]))])
print('damage on tombs in the first 6 s, median M/s',round(S.median(DPS),2))
for k,v in sorted(D.items()): print(k,{q:(len(L),'median',round(S.median(L),1),'below 13 yd',sum(x<13 for x in L)) if q!='gone' else (len(L),'median s',round(S.median(L),1),'max',max(L)) for q,L in v.items()})
for k,v in sorted(G.items()): print('tomb landed',k,len(v),'gone: quarters',[round(x,1) for x in S.quantiles(v,n=4)] if len(v)>1 else v,'after 7.2 s',sum(x>7.2 for x in v))
print(dict(H))
