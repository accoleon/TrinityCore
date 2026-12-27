import sqlite3
for n in ('zi','zn'):
    d=sqlite3.connect('file:%s.sqlite?mode=ro'%n,uri=True);q=lambda s,*a:d.execute(s,a).fetchall()
    st=0;tk_sp={};far=[];bins={};hs=[]
    for i,s0 in q('select instance_id,min(started_ms) from keystone_run group by 1'):
        b=q("select min(t) from event_row where instance_id=? and type='chain' and json_extract(payload,'$.chain')=16220 and json_extract(payload,'$.result')='begin'",i)[0][0]
        e=q("select min(t) from event_row where instance_id=? and type='chain' and t>? and json_extract(payload,'$.trail') is not null",i,b)[0][0]
        if e-b<20000: continue
        w=dict(q('select distinct b.class,m.guid from member_sample m join bot b using(guid) where instance_id=? and t between ? and ? and b.class in (2,6)',i,b,b+5000))
        for sp,c in q('select spell,count(*) from member_aura where guid=? and what=0 and t between ? and ? and spell in (221883,254474,276111,276112,190784) group by 1',w[2],b,e): st+=c
        P={}
        for t,g,x,y in q('select t,guid,x,y from member_sample where guid in (?,?) and t between ? and ?',w[6],w[2],b,e): P.setdefault(t//500,{})[g]=(x/100,y/100)
        run=None
        ks=sorted(k for k in P if len(P[k])==2)
        for a,k in zip(ks,ks[1:]):
            if k-a>2: continue
            D=lambda z:((P[z][w[6]][0]-P[z][w[2]][0])**2+(P[z][w[6]][1]-P[z][w[2]][1])**2)**.5
            v=lambda g:((P[k][g][0]-P[a][g][0])**2+(P[k][g][1]-P[a][g][1])**2)**.5/((k-a)*.5)
            if D(k)>25:
                far.append((v(w[6]),v(w[2])))
            hs.append((v(w[6]),v(w[2])))
        L=[k for k in ks if ((P[k][w[6]][0]-P[k][w[2]][0])**2+(P[k][w[6]][1]-P[k][w[2]][1])**2)**.5>30]
        print(n,i,'steed so far',st,'>30yd at s:',' '.join(str(int(k*.5-s0/1000)) for k in L)[:140])
    m=lambda v,j:sum(x[j] for x in v)/len(v)
    print(n,'steed',st,'far samples',len(far),'of',len(hs),'tank speed %.1f healer %.1f when far; all %.1f %.1f; healer standing when far %d%%'%(m(far,0),m(far,1),m(hs,0),m(hs,1),100*sum(x[1]<1 for x in far)/len(far)))
