"""tender_life.py: every healer creature (Earthwhisper Tender 241814) of the eight keys and of the logs, from its first hit to its death: how long, and for ours by second what the party had as its priority enemy:
it (or another of its entry), another creature (by entry) while it stood in the tank's stack (8 yd beyond its body), nothing; and the seconds it stood off the stack."""
import sqlite3, json, pickle, glob, bisect, math, collections as C, statistics as S
W='/home/accoleon/wowmidnight-runtime/evidence/i1903np/'; ENT=241814; REACH=1.5
c=sqlite3.connect(f'file:{W}bots-events.sqlite?mode=ro',uri=True); TOT=C.Counter()
def lives(P):
    L={}
    for t,sp,ro,s,u,e,a,kd in P['dmg']:
        if e==ENT: x=L.setdefault(u,[t,t,0,False]); x[1]=t; x[2]+=a; x[3]|=kd
    return L
rows=C.defaultdict(list)
for t,p in c.execute("select t,payload from event where run_id=3 and subsystem='Group' and type in('priority_enemy','stand_pack') order by t,id"):
    j=json.loads(p); rows[j['instance_id']].append((t,j))
for fn in sorted(glob.glob(W+'w/ours_*.pkl')):
    P=pickle.load(open(fn,'rb')); L=lives(P); f=lambda t:(t-P['t0'])/1e3; R=rows[P['inst']]
    pe=[(f(t),j['guid'],j['entry']) for t,j in R if 'chain' not in j]; sp=[(f(t),j) for t,j in R if 'units' in j]; pt=[x[0] for x in pe]; st=[x[0] for x in sp]; N=C.Counter(); out=[]
    for u,(a,b,am,kd) in sorted(L.items(),key=lambda x:x[1][0]):
        n=C.Counter()
        for q in range(int(a*2),int(b*2)):
            t=q/2; i=bisect.bisect(st,t)-1; w='no row'
            if i>=0 and t-st[i]<4:
                j=sp[i][1]; near=[x.split(':') for x in j['units'].split(';') if x.startswith(str(ENT)+':')]
                d=[math.hypot(float(x[1])-j['tank_x'],float(x[2])-j['tank_y'])-REACH for x in near]; k=bisect.bisect(pt,t)-1; e=pe[k] if k>=0 else None
                if not d: w='not listed'
                elif min(d)>8: w='all off the stack'
                elif not e or not any(l[0]<=t<=l[1] for l in [(e[0],1e9)]): w='none'
                elif e[2]==ENT: w='it'
                else: w='other %d'%e[2]
                if d and max(d)>8 and min(d)<=8: w+=', another off it'
            n[w]+=.5
        N.update(n); out.append((round(a),round(b-a),'killed' if kd else 'left',dict(n.most_common(4))))
    print(P['key'],'entries',len(L),'median life %.0f'%S.median([x[1] for x in out]),{k:round(v) for k,v in N.most_common()}); TOT.update(N)
    for x in out: print('    ',*x)
print('all keys',{k:round(v) for k,v in TOT.most_common()})
for fn in sorted(glob.glob(W+'w/log_*.pkl')):
    P=pickle.load(open(fn,'rb')); L=lives(P); print(P['key'],'lives',sorted(round(x[1]-x[0]) for x in L.values()))
