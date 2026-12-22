"""pyre.py's refused hops: is a member fighting within 40 / 60 yd of the bot in the first 4 s of the hop (a creature's hit taken, or the bot's own)? The enemies' places are not logged."""
import pickle,json,collections,math,sec
C=collections.Counter()
for s in('dd','df','dg','dn'):
    for P in pickle.load(open(f'p_{s}.pkl','rb')):
        for t,ro,f,ty,pl in P['ev']:
            if f!='navlink' or ty!='cross': continue
            d=json.loads(pl)
            if d['result']!='timed_out' or 'combat' not in (d.get('use_fail') or ''): continue
            h=t-45000; me=sec.interp(P['pos'][ro],h+2000); C[ro,'all']+=1
            if not me: C[ro,'no place']+=1; continue
            best=999
            for r in P['taken']:
                if h<=r[0]<=h+4000 and r[3]:
                    p=sec.interp(P['pos'][r[1]],r[0])
                    if p: best=min(best,math.dist(p[:2],me[:2]))
            C[ro,'fight within 40' if best<=40 else 'fight within 60' if best<=60 else 'fight farther' if best<999 else 'no hit in 4 s']+=1
for k,v in sorted(C.items()): print(k,v)
