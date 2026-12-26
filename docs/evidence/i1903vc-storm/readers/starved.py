"""starved.py SET=ARCHIVE=PERF..: the world updates of each minute (perf.txt, world_tick) under LOW, and check.py's snow field and ridge without the keys of which more than 10 s of that part lie in such a minute.
LOW is read off a neighbouring wave whose starved minutes had 3273 to 8366 updates and whose others had 22509 and more; it is no rule of the server."""
import sys,re,sqlite3,statistics as S
LOW=8500
T='/home/accoleon/wowmidnight/stacks/active/i1903vc/tree/docs/evidence/i1903vc-storm/tables/'
for a in sys.argv[1:]:
    s,db,pf=a.split('=')
    c=sqlite3.connect(f'file:{db}?mode=ro',uri=True)
    t0={n[-2:]:x for n,x in c.execute('select m.name,k.started_ms/1000.0 from keystone_run k join keystone_member m on m.keystone_run=k.id')}
    P=[(int(l.split()[0]),int(re.search(r'calls=(\d+)',l)[1])) for l in open(pf) if ' world_tick ' in l]
    low=[(t-60,t) for t,n in P if n<LOW];ov=lambda x,y:sum(max(0,min(y,b)-max(x,a)) for a,b in low)
    lo=min(t0.values());print(f"{s}: minutes {len(P)}, under {LOW} updates {len(low)}: {[(round(t-lo),n) for t,n in P if n<LOW][:14]} (second of the first key at the minute's end, updates)")
    R={};G=[]
    for l in open(T+f'check-{s}.txt'):
        m=re.match(r'(\w\w) +(\S+) +gather (\S+) Maulers (\S+) boss (\S+)',l)
        if not m: continue
        n,r,g,mm,b=m.groups();o=t0[n];g,mm=float(g),float(mm);b=None if b=='None' else float(b)
        r=R.setdefault(r,{'snow':[],'ridge':[],'sum':[],'keys':0});r['keys']+=1
        if ov(o+g,o+mm)<=10: r['snow'].append(mm-g)
        if b and ov(o+mm,o+b)<=10: r['ridge'].append(b-mm)
        if b and ov(o+g,o+b)<=10: r['sum'].append(b-g)
    for r,d in R.items(): print('  ',r,'keys',d['keys'],{k:(len(v),round(S.median(v)) if v else None) for k,v in d.items() if k!='keys'},'(keys left, median s)')
    print('   seconds 20-100 of a key in a low minute:',{n:round(ov(o+20,o+100)) for n,o in t0.items()})
