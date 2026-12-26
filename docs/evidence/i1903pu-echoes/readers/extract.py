"""Replay input for the drop planner: floor cells and per Maul the bearers, members, boss and later cover places. extract.py > replay.txt"""
import sqlite3,re,math,json,collections as C,bisect
c=sqlite3.connect('file:pb.sqlite?mode=ro',uri=True); RUN=2
q=c.execute
ks={i:(s,k) for k,i,s in q('select id,instance_id,started_ms from keystone_run where run_id=2')}
# game ms -> epoch per instance: match the pull line to encounter begin
eng={};ev=C.defaultdict(list)
for l in open('pb-Server.log',errors='replace'):
    m=re.search(r'\[(\d+)\] i(\d+) (.*)',l)
    if m: ev[int(m[2])].append((int(m[1]),m[3]))
off={}
g=q("select t,instance_id from damage_taken where run_id=2 and spell=1297793 order by t").fetchall()
for i in ev:
    a=[t for t,s in ev[i] if 'final hit: knockback' in s]; b=[t for t,j in g if j==i]
    if a and b: off[i]=b[-1]-a[-1] if False else None
    # first hit of the first Onslaught
    a=[t for t,s in ev[i] if 'Defensive Stance up' in s or 'Defensive Stance down' in s]
    if a and b: off[i]=b[0]-a[0]
print('#off',off)
cells=C.Counter()
def cell(x,y): return (round((x-4992)/2),round((y+4850)/2))
for x,y in q("select x/100.0,y/100.0 from member_sample where run_id=2 and map=2825 and z between -2500 and -2200 and x between 494500 and 503900 and y between -489700 and -480300"): cells[cell(x,y)]+=1
L=json.load(open('../../i1903pb/work/logs.json'))
for run,r in L.items():
    ons=[e['timestamp'] for e in r['ecasts'] if e['abilityGameID']==1297792]
    for k in('taken','casts'):
        for e in r[k]:
            if 'x' in e and min(ons)-10000<e['timestamp']<max(ons)+20000 and e.get('resourceActor') in(1,2):
                x,y=e['y']/100,-e['x']/100
                if abs(x-4992)<47 and abs(y+4850)<47: cells[cell(x,y)]+=1
S=set(cells)
# close holes: a cell with floor on two opposite sides within 2 cells
for _ in range(3):
    add=set()
    for i in range(-23,24):
        for j in range(-23,24):
            if (i,j) in S: continue
            h=any((i-a,j) in S for a in(1,2)) and any((i+a,j) in S for a in(1,2)); v=any((i,j-a) in S for a in(1,2)) and any((i,j+a) in S for a in(1,2))
            if h or v: add.add((i,j))
    S|=add
print('FLOOR',len(S),*[f'{i},{j}' for i,j in sorted(S)])
names={n:gd for gd,n in q('select guid,name from bot')}
role={(k,n):ro for k,n,ro in q('select keystone_run,name,role from keystone_member')}
bossu=[u for u, in q("select id from unit where entry=246404")]
for i in sorted(ev):
    if i not in off: continue
    pull=[t for t,s in ev[i] if 'engaged by' in s]
    mauls=[(t,s) for t,s in ev[i] if 'Echoing Maul marks' in s]; leaps=[(t,re.search(r"leaps behind (\S+) to \(([-\d.]+), ([-\d.]+)",s)) for t,s in ev[i] if 'leaps behind' in s]
    fury=[t for t,s in ev[i] if 'channel ends' in s]
    mem=[n for (k,n) in role if k==ks[i][1]]
    for t,s in mauls:
        T=t+off[i]; ms=re.findall(r'(\w+) \(([-\d.]+), ([-\d.]+)\) result',s)
        pos={}
        for n in mem:
            r=q('select x/100.0,y/100.0,hp from member_sample where run_id=2 and guid=? and t between ? and ? order by abs(t-?) limit 1',(names[n],T-3000,T+3000,T)).fetchone()
            if r and r[2]>0: pos[n]=r[:2]
        b=None
        for u in bossu:
            b=q('select x/100.0,y/100.0,100.0*hp/max_hp from creature_sample where run_id=2 and instance_id=? and unit=? and t between ? and ? order by abs(t-?) limit 1',(i,u,T-4000,T+4000,T)).fetchone()
            if b: break
        nx=[m for lt,m in leaps if lt>t]; f=sum(1 for x in fury if x<t)
        p=[x for x in pull if x<=t]
        print('MAUL',i,(t-p[-1])/1000,len(p),f,b and '%.1f %.1f %.1f'%b,'BEAR',len(ms),*[f'{x},{y},{role[ks[i][1],n]}' for n,x,y in ms],'MEM',*[f'{pos[n][0]:.1f},{pos[n][1]:.1f},{role[ks[i][1],n]}' for n in pos if n not in[m[0] for m in ms]],'NEXT',*(f'{m[2]},{m[3]}' for m in nx[:1]))
