import sqlite3,sys
f,run,g=sys.argv[1],int(sys.argv[2]),[int(x) for x in sys.argv[3].split(',')]
ents=(186118,186163,196767,196680)
c=sqlite3.connect('file:%s?mode=ro'%f,uri=True)
for b in g:
    ev=[]
    q="select d.t,u.entry,%s,%s,%s from %s d join unit u on u.id=d.%s where d.run_id=? and d.guid=? and u.entry in (%s) order by d.t"
    E=','.join(map(str,ents))
    ev+=[(r[0],'in',r[1],r[2] or 0,r[3],r[4]) for r in c.execute(q%('d.damage','d.hp','d.killed','damage_taken','source',E),(run,b))]
    ev+=[(r[0],'out',r[1],r[2] or 0,None,r[3]) for r in c.execute(q%('d.amount','0','0','damage_done','target',E),(run,b))]
    ev.sort(key=lambda e:e[0])
    fights=[];cur=[]
    for e in ev:
        if cur and e[0]-cur[-1][0]>12000: fights.append(cur);cur=[]
        cur.append(e)
        if e[1]=='in' and e[5]: fights.append(cur);cur=[]
    if cur: fights.append(cur)
    for F in fights:
        d=(F[-1][0]-F[0][0])/1000
        o={};i={}
        for e in F: (o if e[1]=='out' else i).setdefault(e[2],[0,0]); x=(o if e[1]=='out' else i)[e[2]]; x[0]+=e[3];x[1]+=1
        hp0=next((e[4] for e in F if e[1]=='in'),None)
        dead=F[-1][1]=='in' and F[-1][5]
        import time
        print(b,time.strftime('%H:%M:%S',time.gmtime(F[0][0]/1000)),'%4.0fs'%d,'hp0',hp0,'DEAD' if dead else '    ','out',{k:tuple(v) for k,v in o.items()},'in',{k:tuple(v) for k,v in i.items()})
