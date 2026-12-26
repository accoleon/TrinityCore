"""lead.py LOGS.json DB...: how near the walk of the patrolling Spirit of Hunger 11000565 the tank leads the second gather, from the Keen-Eyed Strikers to its stand: the least yards and the seconds
nearer than 16.5 and 20 yd, with its points each 3 s; the logs first, then our keys, * where the patrol joined."""
import json,sys,math,sqlite3
P=[(4166.99,-5071.39),(4162.13,-5090.81),(4161.43,-5116.5),(4167.58,-5133.18),(4194.32,-5151.53)]
def yd(x,y):
    b=1e9
    for (ax,ay),(bx,by) in zip(P,P[1:]):
        dx,dy=bx-ax,by-ay; t=max(0,min(1,((x-ax)*dx+(y-ay)*dy)/(dx*dx+dy*dy))); b=min(b,math.hypot(x-ax-t*dx,y-ay-t*dy))
    return b
def show(name,T,t0):
    T=[p for p in T if t0-2<=p[0]<=t0+60]
    out=[]
    for p in T:
        out.append(p)
        if math.hypot(p[1]-4128,p[2]+5122)<14: break
    if not out: print(name,'no places'); return
    D=[(yd(p[1],p[2]),p) for p in out]; near=sum(max(0,min(3,b[0]-a[0])) for a,b in zip(out,out[1:]) if yd(*a[1:3])<16.5); n20=sum(max(0,min(3,b[0]-a[0])) for a,b in zip(out,out[1:]) if yd(*a[1:3])<20)
    pts=[];l=-9
    for p in out:
        if p[0]-l>=2.5: pts.append((round(p[1])-4100,round(p[2])+5100)); l=p[0]
    print(f"{name} from {out[0][0]:.0f} to {out[-1][0]:.0f} least {min(D)[0]:.0f} yd, {near:.0f} s under 16.5, {n20:.0f} s under 20 | {pts}")
TANK=('Guardian','Blood','Brewmaster','Protection','Vengeance')
for l in json.load(open(sys.argv[1])):
    if 'units' not in l or (l['level'] or 0)<19: continue
    m=next((m for m,s in l['specs'].items() if any(k in s for k in TANK)),None); T=[tuple(p) for p in l['members'][m]]
    f=[u['first'] for u in l['units'] if u['entry']==241816 and u['pos'] and u['first']<250 and math.hypot(u['pos'][0][1]-4217,u['pos'][0][2]+5144)<15]
    if f: show('log '+l['run'][-8:],T,min(f))
    else: print('log',l['run'][-8:],'no Strikers there')
for db in sys.argv[2:]:
    c=sqlite3.connect(f'file:{db}?mode=ro',uri=True)
    for k,run,inst,st,route in c.execute('select id,run_id,instance_id,started_ms,route from keystone_run').fetchall():
        g,n=c.execute("select guid,name from keystone_member where keystone_run=? and role='tank'",(k,)).fetchone()
        b=c.execute("select min(begin_ms) from creature_combat join unit u on u.id=unit where run_id=? and instance_id=? and u.entry=241816 and begin_x between 4205 and 4230 and begin_y between -5160 and -5130",(run,inst)).fetchone()[0]
        j=c.execute("select count(*) from creature_combat join unit u on u.id=unit where run_id=? and instance_id=? and u.entry=245855 and begin_x>4145 and begin_x<4210 and begin_ms<?",(run,inst,st+420000)).fetchone()[0]
        if b: show(f"{n[-2:]}{'*' if j else ' '} {route[-8:]}",[((t-st)/1000,x/100,y/100) for t,x,y in c.execute('select t,x,y from member_sample where run_id=? and guid=? and t between ? and ? order by t',(run,g,b-3000,b+62000))],(b-st)/1000)
