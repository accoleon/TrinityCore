"""after.py FILE.sqlite...: what a member (no tank) gets in the 3 s after it first falls below 35 % of its maximum health (key seconds 0 to 230): effective healing by source and spell, the next hits, the seconds until it is
above 50 %, whether it dies; both sides."""
from hunger import *
from lows import nm
import lows
def heals(K):
    p=W+'heal-'+K['label'].replace(' ','_')+'.pkl'
    if os.path.exists(p): return pickle.load(open(p,'rb'))
    H=[]
    if 'ev' in K:
        c=sqlite3.connect(f"file:{os.environ['VF_WORK']}/{K['label'].split()[0]}.sqlite?mode=ro",uri=True);cols=[x[1] for x in c.execute('pragma table_info(heal_done)')]
        S=K['start'];G=','.join(map(str,K['members']));u=K['unit'];byname={}
        tg='target' ;am='effective' if 'effective' in cols else 'amount'
        names={n:g for g,(n,_,_) in K['members'].items()}
        for r in c.execute(f"select t,guid,target,spell,{am} from heal_done where run_id=? and guid in ({G}) and t between ? and ?",(K['run'],S,S+HI*1000+5000)):
            n=u.get(r[2]);g=names.get(n[1]) if n else (r[2] if r[2] in K['members'] else None)
            if g is None and r[2] in K['members']: g=r[2]
            H.append(((r[0]-S)/1000,r[1],g,r[3],r[4] or 0))
    else:
        m=MC();r=m.resolve_ref(K['route'],m.WclCache(pathlib.Path('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs')));pl=r.players();ow=r.owner()
        for e in r.events('Healing','Friendlies',-60,700,check=False):
            if e['type']=='heal' and e.get('targetID') in pl and 0<=r.fs(e['timestamp'])<=HI+5: H.append((r.fs(e['timestamp']),ow.get(e['sourceID'],e['sourceID']),e['targetID'],e['abilityGameID'],e.get('amount',0)))
    pickle.dump(H,open(p,'wb'));return H
def row(n,L):
    N=0;D=0;src=C.Counter();sp=C.Counter();up=[];got=[];hit=[];det=[]
    for K in L:
        H=heals(K)
        for g,(nme,s,ro) in K['members'].items():
            if ro=='tank': continue
            v=sorted([(p[0],p[3]/p[4],p[4]) for p in K['pos'].get(g,()) if p[4] and 0<=p[0]<=HI]+[(x[0],x[8]/x[9],x[9]) for x in K['taken'] if x[1]==g and x[9] and x[8] is not None and x[5] and 0<=x[0]<=HI]);last=-99;dead=[t for t,q_ in K['dead'] if q_==g]
            for i,(t,h,mx) in enumerate(v):
                if h<.35 and t-last>8 and h>0 and not any(d<t<d+90 for d in dead):
                    last=t;N+=1;w=[x for x in H if x[2]==g and t<=x[0]<=t+3];tot=sum(x[4] for x in w)/mx;got.append(tot)
                    for x in w: src[K['members'].get(x[1],(0,0,'other'))[2] if x[1]!=g else 'self']+=x[4]/mx;sp[nm(K,x[3])+('' if x[1]!=g else ' (self)')]+=x[4]/mx
                    hit.append(sum(x[5] for x in K['taken'] if x[1]==g and t<x[0]<=t+3)/mx);u=next((a-t for a,b,_ in v[i:] if b>=.5),None);up.append(u if u is not None else 99);D+=any(t<=d<=t+8 for d in dead)
    print(f"{n} ({len(L)}): falls below 35% {N} ({N/len(L):.1f} a party), died within 8 s {D} | hit in the next 3 s {q(hit):.0%} p90 {q(hit,.9):.0%} | healed in them: median {q(got):.0%} p25 {q(got,.25):.0%} | above 50% again after {q(up):.1f} s, p90 {q(up,.9):.1f} | mean by source "+', '.join(f'{k} {v/N:.0%}' for k,v in src.most_common(4))+' | '+', '.join(f'{k} {v/N:.0%}' for k,v in sp.most_common(12)))
L=[K for K in map(log,[r for r in RUNS if r not in('22759760','27702609')]) if K['level']>=18]
row('logs +18 and above',L);row('of these, Holy Paladin',[K for K in L if any('Paladin-Holy'==str(m[1]) for m in K['members'].values())])
for p in sys.argv[1:]: row(p,keys(p))
