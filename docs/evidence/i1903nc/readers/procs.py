"""procs.py PICKLES: every ranged damaging cast of the tank on a creature not on a member (rotation cast_verified/moving_cast with a target out of melee), with a creature nobody had
pulled within the proc's circle of the target: the attacks the rule holds. Places: each spawn's place at its first `pull.engaged` row of the party; patrols stand there, so their
number is a guess."""
import pickle,sys,math,os,collections as C
REACH=10+1+2.0   # radius, instant margin, combat reach
RANGED={195292,'195292'}
for f in sorted(os.listdir(sys.argv[1])):
    P=pickle.load(open(f'{sys.argv[1]}/{f}','rb')); ev=P['ev']; tank=[g for g,m in P['mem'].items() if m in('Blood','Brewmaster')][0]
    first={}; at={}
    for t,g,a,b,q,x,z in ev:
        if a=='pull' and b=='engaged' and q.get('spawn_id') and q['spawn_id'] not in first: first[q['spawn_id']]=t; at[q['spawn_id']]=(q['x'],q['y'],q['guid'],q['name'])
    guid={v[2]:(k,v) for k,v in at.items()}
    n=held=0; rows=[]; used=C.defaultdict(float); last=-99
    pos=None; seen=set()
    for t,g,a,b,q,x,z in ev:
        if g==tank and x is not None: pos=(x,z)
        if not(g==tank and a=='damage' and b=='done' and q.get('kind')=='spell' and q.get('spell') in(195292,121253,115181,100780,205523)): continue
        k=guid.get(q.get('target_guid'))
        if not k or not pos: continue
        # the target's place: its spawn place while it was pulled less than 2 s ago, else the tank (it came)
        s,(cx,cy,_,name)=k
        if t-first[s]>2.0: continue
        d=math.dist(pos,(cx,cy))
        if d<8: continue
        n+=1
        near=[o for o,v in at.items() if first[o]>t-.05 and o!=s and math.dist(v[:2],(cx,cy))<=REACH and first[o]-t<120 and abs(first[o]-first[s])>.3]
        if near and t-last>3: held+=1; last=t; rows.append((round(t),q['spell'],name,round(d),near))
    print(P['s'],P['lv'],'ranged strikes on a creature still at its place',n,'held',held,rows)
