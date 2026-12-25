"""The three corrected faults over 0-300 s of each key:
dropped: the healer's order dropped a cast (`blow_heal` drops_cast); again: a drop within 4 s of the one before (in turn);
full: the order cast a heal on a member at full health (`blow_heal` cast, hp_pct 100), by instant and cast time;
left: a death where the victim was within 40 yd of the living healer in the last 8 s, the healer was farther than 40 yd at the fall and had neared the tank.
python3 faults.py <archive> <run>"""
import sys,math,collections
from common import *
c=open_db(sys.argv[1]); run=int(sys.argv[2]); T=collections.Counter()
for n,inst,s,rt,M in keys(c,run):
    h=[g for g in M if 'heal' in M[g][2]][0]; tank=[g for g in M if M[g][2]=='tank'][0]
    S=samples(c,run,M,s,s+300000); C=collections.Counter(); last=None; lines=[]
    for t,p in c.execute("select t,payload from event_row where run_id=? and guid=? and type='blow_heal' and t between ? and ? order by t",(run,h,s,s+300000)):
        p=json.loads(p)
        if p['what']=='drops_cast':
            C['dropped']+=1; C['again']+=bool(last and t-last<=4000); last=t
        elif p['what']=='cast':
            C['orders']+=1
            if p.get('hp_pct',0)>=99.999: C['full_instant' if not p.get('cast_ms') else 'full_cast']+=1
    for ft,g,_ in falls(c,run,s,M,300):
        if g==h: continue
        d=[(at(S[h],ft-b*1000),at(S[g],ft-b*1000),at(S[tank],ft-b*1000)) for b in range(8,-1,-1)]
        d=[x for x in d if all(x) and x[0][4]]
        if d and any(math.dist(p[1:3],v[1:3])<=40 for p,v,_ in d):
            p,v,tk=d[-1]; p0,_,tk0=d[0]
            if math.dist(p[1:3],v[1:3])>40 and math.dist(p[1:3],tk[1:3])<math.dist(p0[1:3],tk0[1:3]): C['left']+=1; lines.append(f"      left at {(ft-s)/1000:.1f} s")
    T.update(C)
    print(f"{rt:13s} {n} orders {C['orders']:3d} dropped {C['dropped']:2d} again {C['again']:2d} | full instant {C['full_instant']:2d} with cast time {C['full_cast']:2d} | left {C['left']}",*lines,sep='\n' if lines else '')
print('all keys:',{k:T[k] for k in ('orders','dropped','again','full_instant','full_cast','left')})
