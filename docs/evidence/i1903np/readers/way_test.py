"""way_test.py [radius yd]: over the eight keys, each second in which an Earthwhisper Tender 241814 stands more than 12 yd beyond its body from the standing tank: whether a living dealer with an interrupt has a
clear way by BotCasterEscort::WayClear to the caster's body (before) and by KickWayClear to where it interrupts (after). Unpulled creatures at their places at rest (a patrol's walk is not known, so both columns are
a lower bound of what is blocked), members at their last event with a place of the last 3 s. The interrupt's own cooldown and the member's health are not asked."""
import sqlite3, json, pickle, glob, math, sys, bisect, collections as C
W='/home/accoleon/wowmidnight-runtime/evidence/i1903np/'; R=float(sys.argv[1]) if len(sys.argv)>1 else 26.0; T=__file__.rsplit('/docs/evidence',1)[0]
KICK={57994:30,1766:5,6552:5,93985:13,47528:15}
c=sqlite3.connect(f'file:{W}bots-events.sqlite?mode=ro',uri=True); SP={}
for l in open(T+'/docs/evidence/i1903ky/spawns.tsv'):
    a=l.rstrip('\n').split('\t')
    if a[0].isdigit() and int(a[1]) in(241808,241809,241813,241814,241816,241872,241874,241876,241911,245855,241869,245752): SP[int(a[0])]=(int(a[1]),float(a[3]),float(a[4]))
def clear(ax,ay,bx,by,D):
    dx,dy=bx-ax,by-ay; l=dx*dx+dy*dy
    for x,y in D:
        k=max(0,min(1,((x-ax)*dx+(y-ay)*dy)/l)) if l else 0; n=math.hypot(ax+dx*k-x,ay+dy*k-y)
        if n<R and n<math.hypot(ax-x,ay-y)-.1: return False
    return True
tot=C.Counter()
for fn in sorted(glob.glob(W+'w/ours_*.pkl')):
    P=pickle.load(open(fn,'rb')); K=P['key']; N={g:n for g,n in c.execute('select guid,name from bot') if n.endswith(K)}; G=','.join(map(str,N)); kick={}; pos=C.defaultdict(list)
    for g,p in c.execute(f"select guid,payload from event where run_id=3 and guid in({G}) and type='interrupt_outcome'"):
        s=json.loads(p)['kick_spell']
        if s in KICK: kick[g]=KICK[s]
    for t,g,x,y in c.execute(f"select t,guid,x,y from event where run_id=3 and guid in({G}) and x is not null order by t"): pos[g].append((t,x,y))
    T_={g:[q[0] for q in v] for g,v in pos.items()}; pulled={}; n=C.Counter(); rows=[]
    for t,y,p in c.execute("select t,type,payload from event where run_id=3 and subsystem='Group' and type in('engaged','kill','stand_pack') order by t,id"):
        j=json.loads(p)
        if j.get('instance_id')!=P['inst']: continue
        if y!='stand_pack':
            if j.get('spawn_id'): pulled.setdefault(j['spawn_id'],t)
        elif j['stand'] and not j['tank_moving']: rows.append((t,j))
    for i,(t,j) in enumerate(rows):
        dt=min(2.0,(rows[i+1][0]-t)/1e3) if i+1<len(rows) else 0; D=[(x,y) for s,(e,x,y) in SP.items() if pulled.get(s,1e18)>t]
        for u in j['units'].split(';'):
            u=u.split(':')
            if u[0]!='241814': continue
            x,z=float(u[1]),float(u[2])
            if math.hypot(x-j['tank_x'],z-j['tank_y'])-1.5<=12: continue
            a=b=k=0
            for g,r in kick.items():
                i2=bisect.bisect_right(T_[g],t)-1
                if i2<0 or t-T_[g][i2]>3000: continue
                q=pos[g][i2]; yd=math.dist(q[1:],(x,z)); w=max(0,yd-3-(r-3 if r>8 else 0)); f=min(1,w/yd) if yd else 0; k+=1
                a+=clear(q[1],q[2],x,z,D); b+=w<=0 or clear(q[1],q[2],q[1]+(x-q[1])*f,q[2]+(z-q[2])*f,D)
            if not k: n['no place known']+=dt; continue
            n['far']+=dt; n['before: nobody']+=dt*(not a); n['after: nobody']+=dt*(not b)
    tot+=n; print(K,{k:round(v) for k,v in n.items()})
print('radius',R,'all',{k:round(v) for k,v in tot.items()})
