"""rates.py: casts a minute inside and outside Incarnation by enemies fought: the logged Guardians and the staged ones (final windows)."""
import sqlite3,json,bisect,collections as C
AB={192081:'Ironfur',77758:'Thrash',8921:'Moonfire',33917:'Mangle',22842:'FrenzReg',6807:'Maul',204066:'Beam',102558:'Inc',1269658:'WildG',22812:'Bark'}
R=C.defaultdict(C.Counter);M=C.Counter();FR=C.defaultdict(list)
def add(who,D,casts,inc):
    T=[d[0] for d in D]
    def en(t):
        i=bisect.bisect_left(T,t-3000);j=bisect.bisect_right(T,t+500);return len({d[1] for d in D[i:j]})
    I=lambda t:any(a<=t<=b for a,b in inc)
    cls=lambda n:'1' if n<=1 else '2-4' if n<5 else '5-9' if n<10 else '10+'
    for t in range(T[0],T[-1],250):
        n=en(t)
        if n: M[who,I(t),cls(n)]+=250/60000; M[who,I(t),'all']+=250/60000
    for t,ab,hp in casts:
        n=en(t)
        if n and ab in AB:
            for k in(cls(n),'all'): R[who,I(t),k][ab]+=1
            if ab==22842: FR[who].append((hp,I(t)))
for g in('g20','g22','g23','g24','g25a'):
    r=sqlite3.connect(g+'.sqlite')
    D=[(t,(tg,json.loads(js).get('targetInstance'))) for t,tg,js in r.execute("select t,tgt,js from ev where side='source:DamageDone' and type='damage' order by t")]
    inc=[];on=None
    for t,ty in r.execute("select t,type from ev where side='target:Buffs' and ab=102558 order by rowid"):
        if ty=='applybuff': on=t
        elif ty=='removebuff': inc.append((on or 0,t));on=None
    ca=[(t,ab,100*(j:=json.loads(js)).get('hitPoints',0)/max(1,j.get('maxHitPoints',1))) for t,ab,js in r.execute("select t,ab,js from ev where side='source:Casts' and type='cast' order by t")]
    add('log',D,ca,inc)
m={a.split()[0]:int(a.split()[1]) for a in open('/home/accoleon/wowmidnight-runtime/evidence/i1903lv/win-f4.txt')}
c=sqlite3.connect('ours.sqlite');G={a:b[-1] for a,b in c.execute("select guid,name from bot") if b.startswith('Brelgeif')}
for lab,a,b,bots in(('one dummy',m['dummies'],m['dummies-end'],'ab'),('eight dummies',m['dummies'],m['dummies-end'],'cd'),('six creatures',m['group'],m['group-end'],'abcd')):
    for q in G:
        if G[q] not in bots: continue
        D=[(t,json.loads(p)['target_guid']) for t,p in c.execute("select t,payload from event where guid=? and t between ? and ? and subsystem='Combat' and feature='damage' and type='done' order by t",(q,a,b))]
        ca=[(t,(j:=json.loads(p))['spell'],j) for t,p in c.execute("select t,payload from event where guid=? and t between ? and ? and feature='rotation' and type in('cast_verified','cast_unverified') order by t",(q,a,b))]
        inc=[(t,t+33000) for t,s,_ in ca if s==102558]
        mx=max([json.loads(p)['target_max_hp'] for p, in c.execute("select payload from event where guid=? and t between ? and ? and feature='heal' and type='done'",(q,a,b))] or [1])
        add(lab,D,[(t,s,100*j.get('hp_from',mx)/mx) for t,s,j in ca],inc)
print('%-14s %-5s %-4s %6s'%('who','Inc','n','min'),' '.join('%8s'%v for v in AB.values()))
for k in sorted(M,key=str): 
    if M[k]>.4: print('%-14s %-5s %-4s %6.1f'%(k[0],k[1],k[2],M[k]),' '.join('%8.1f'%(R[k][a]/M[k]) for a in AB))
for w,v in FR.items():
    print('Frenzied Regeneration by health',w,len(v),' '.join('%s %.0f%%'%(n,100*sum(lo<=x[0]<hi for x in v)/len(v)) for n,lo,hi in(('95+',95,999),('80-95',80,95),('60-80',60,80),('40-60',40,60),('<40',0,40))),'in Incarnation %.0f%%'%(100*sum(x[1] for x in v)/len(v)))
