import sqlite3,statistics as S
c=sqlite3.connect('l.db'); names=dict(c.execute('select id,name from ab'))
def q(v,p): v=sorted(v); return v[min(len(v)-1,int(p*len(v)))]
def side(rows,life):
    d={}
    for k,e,u,a,t in rows: d.setdefault((e,a),{}).setdefault((k,u),[]).append(t)
    r={}
    for ea,us in d.items():
        f=[];iv=[]
        for ku,ts in us.items():
            ts.sort(); t0=life.get((ku[0],ea[0],ku[1]))
            if t0 is not None: f.append(ts[0]-t0)
            iv+= [b-a for a,b in zip(ts,ts[1:])]
        r[ea]=(f,iv,sum(map(len,us.values())))
    return r
life={}
for k,e,u,t in c.execute("select log,entry,unit,min(t) from (select log,entry,unit,t from hit union all select log,entry,unit,t from ec) group by 1,2,3"): life[k,e,u]=t
beg={r[0] for r in c.execute("select distinct ability from ec where type='begincast'")}
L=side([r[:5] for r in c.execute("select log,entry,unit,ability,t,type from ec") if (r[5]=='begincast')==(r[3] in beg)],life)
ol={(k,e,u):t for k,e,u,t in c.execute("select i,entry,unit,min(t) from (select i,entry,unit,t from od union all select i,entry,unit,min(t) t from oc where type!='enemy_cast_end' group by 1,2,3) group by 1,2,3")}
O=side([r[:5] for r in c.execute("select i,entry,unit,ability,t,type from oc where type!='enemy_cast_end'") if (r[5]=='enemy_cast_begin')==(r[3] in beg)],ol)
f=lambda v:' - ' if not v else '%.1f/%.1f/%.1f'%(q(v,.1),q(v,.5),q(v,.9))
print('entry ability name | n/key log ours | first p10/50/90 log | ours | interval log | ours')
for ea in sorted(set(L)|set(O)):
    l=L.get(ea,([],[],0)); o=O.get(ea,([],[],0))
    if l[2]/20<0.3 and o[2]/14<0.3: continue
    print(ea[0],ea[1],names.get(ea[1],'')[:22],'| %.1f %.1f |'%(l[2]/20,o[2]/14),f(l[0]),'|',f(o[0]),'|',f(l[1]),'|',f(o[1]))
