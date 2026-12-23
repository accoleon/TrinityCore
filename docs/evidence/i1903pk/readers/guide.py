"""The recorded marks at the guide's current tank spots: each Maul moved with the boss to the place CoverPlace gives, planned with what the server
knows as the marks land (the boss's place, the guide's spot, the walk's side). `before` cannot be moved with them and is left out."""
import runpy,sys,subprocess,collections,math,statistics as st
A=sys.argv[1:] or ['14','7','2']; sys.argv=['replay.py']+A
import io,contextlib
with contextlib.redirect_stdout(io.StringIO()): G=runpy.run_path('replay.py')
W,T,hyp,OFF,S,rows,cells,role,gid=[G[k] for k in ('W','T','hyp','OFF','S','rows','cells','role','gid')]
SPOT=[(5006.5,-4835),(4996.5,-4843),(4991.5,-4849.5),(4985.5,-4854),(4980.5,-4857)]
side=math.atan2(SPOT[-1][1]-SPOT[0][1],SPOT[-1][0]-SPOT[0][0]); print('side %.0f deg'%math.degrees(side))
place=[(x-6*math.cos(side),y-6*math.sin(side)) for x,y in SPOT]
# the spot in force at each Maul: 6 Mauls over the fight, the guide's five health bands in turn
band=[0,1,1,2,3,4]
inp=list(rows); K=float(A[2]); keep={}
for w in W:
    if w['k']==0: inp.append('P '+w['i'])
    elif w['k']%2==0: inp.append('D 6')
    now=place[band[max(w['k']-1,0)]]; nxt=place[band[w['k']]]; keep[w['key']]=(now,nxt)
    d=(now[0]-w['cur'][0],now[1]-w['cur'][1]); pi=int(w['i'])-1; t=[m for m in G['ours'][w['i']]['mauls']][w['k']]['t']+OFF
    inp.append(f"M {w['key']} {nxt[0]} {nxt[1]} {side} 2 {now[0]} {now[1]} 10.9 {K} {nxt[0]} {nxt[1]} 10.9 {K}")
    P=[T[95+5*pi+r].at(t) for r in range(5)]; mk=[gid(n,pi) for n in w['marks']]
    for n,(x,y) in w['marks'].items():
        a=P[0] if role(gid(n,pi))=='healer' else P[1]; inp.append(f'b {n} {x+d[0]} {y+d[1]} 22 {a[0]+d[0]} {a[1]+d[1]} 37')
    for r in range(5):
        if 95+5*pi+r not in mk: inp.append(f'm {P[r][0]+d[0]} {P[r][1]+d[1]}')
    inp.append('.')
r=subprocess.run([S+'i1903pk-replay',A[0],A[1]],input='\n'.join(inp)+'\n',capture_output=True,text=True)
D=collections.defaultdict(dict); walk=[]; miss=0
for l in r.stdout.splitlines():
    if l[0]=='P': continue
    k,n,f,x,y,wk=l.split()
    if f=='1': D[k][n]=(float(x),float(y)); walk.append(float(wk))
    else: miss+=1
free=collections.defaultdict(list); ring=[]; inp=[]
for w in W:
    c=w['k']//2; al=[p for v in W if v['i']==w['i'] and 2*(c-1)<=v['k']<=w['k'] for p in D[v['key']].values()]
    free[w['k']].append(sum(all(hyp(q,p)>8 for p in al) for q in cells)/len(cells))
    rg=[q for q in cells if 3<=hyp(q,keep[w['key']][1])<=10.9]; ring.append(sum(all(hyp(q,p)>8 for p in al) for q in rg)/len(rg))
    if w['k']%2:
        b=keep[w['key']][1]; z=(b[0]+10*math.cos(side),b[1]+10*math.sin(side)); inp.append(f"Z {w['key']} {z[0]} {z[1]} 3")
        for i,(dx,dy) in enumerate([(-4,0),(-2,1.5),(-2,-1.5),(3,6),(0,2)]): inp.append(f'm {int(i==0)} 7 1 {.12 if i==0 else .27} {z[0]+dx} {z[1]+dy}')
        inp+= [f'r {p[0]} {p[1]}' for p in al]+['.']
o=[l.split() for l in subprocess.run([S+'i1903pk-charges'],input='\n'.join(inp)+'\n',capture_output=True,text=True).stdout.splitlines()]
print('free floor % by wave',' '.join('%.0f'%(100*st.mean(v)) for v in free.values()),'boss ring free %.0f%%'%(100*st.mean(ring)),'walk med %.1f p90 %.1f sum a party %.0f, no spot %d'%(st.median(walk),sorted(walk)[int(.9*len(walk))],sum(walk)/4,miss),r.stderr.strip())
print('Fury: Echoes %d through %d tank %d others %d'%(sum(int(l[1]) for l in o),sum(int(l[2]) for l in o),sum(int(l[3]) for l in o),sum(sum(map(int,l[4:8])) for l in o)))
if 'show' in A:
    for k,v in D.items(): print(k,'boss',[round(q) for q in keep[k][0]],'->',[round(q) for q in keep[k][1]],{n[:3]:tuple(round(q) for q in p) for n,p in v.items()})
