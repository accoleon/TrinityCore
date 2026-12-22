import sqlite3,json,statistics as st,collections as C
c=sqlite3.connect('/tmp/lt-ref.sqlite')
for sp in('Paladin-Holy','DeathKnight-Blood'):
    A=[]
    for t,js in c.execute("select t,js from ev where spec=? and kind='cast' and pet=0 order by t",(sp,)):
        e=json.loads(js)
        if e.get('resourceActor')==1 and e.get('attackPower'): A.append((t,e['attackPower'],e.get('spellPower'),e.get('versatility')))
    ap=sorted(a[1] for a in A); print(sp,len(A),'AP p10/50/90',ap[len(ap)//10],ap[len(ap)//2],ap[9*len(ap)//10],'SP',st.median(a[2] for a in A),'first170',st.median(a[1] for a in A if a[0]<170),'vers',st.median(a[3] or 0 for a in A))
    import bisect; T=[a[0] for a in A]
    B=C.defaultdict(list)
    for ab,nm,pet,t,un,hit in c.execute("select ab,name,pet>0,t,unmit,hit from ev where spec=? and kind='damage' and unmit>0 and hit=1",(sp,)):
        i=bisect.bisect(T,t)-1
        if i>=0 and t-T[i]<4: B[(ab,nm,pet)].append(un/A[i][1])
    for k,v in sorted(B.items(),key=lambda x:-len(x[1])*st.median(x[1]))[:18]: q=sorted(v); print('  ',k,len(v),'unmit/AP p10 %.3f p50 %.3f p90 %.3f'%(q[len(q)//10],q[len(q)//2],q[9*len(q)//10]))
