# The healer at every Onslaught an order was given for: what it would have kept with no defensive of its own, from the recorded hits. A hit taken under Divine Protection is raised by 1/0.77,
# one under Divine Shield (no damage recorded) by the median uncovered hit of that pull; Holy Bulwark's absorb follows the logged rule; 8 % of maximum health a second is healed between the hits.
import sys, statistics as st; sys.path.insert(0,'/tmp/rc/ev/i1903qz/readers'); import mj
out=[]
for d,lab in (('/tmp/rc/pz','qz'),('/tmp/rc/pr','qr')):
    for P in mj.load(d):
        hl=[g for g,s in P['mem'].items() if s=='Holy'][0]
        for k,x in enumerate([x for x in P["enc"] if x[0]=="Nalorakk"],1):
            E=[e for e in P['ev'] if e[1]==hl and x[1]-600<e[0]<=x[2]+1]
            S=0.; nt=None; up=False; end=0; mh=964000; au=set(); H=[]
            for i,e in enumerate(E):
                while nt is not None and nt<=e[0]:
                    S=max(S,min(S+.02*mh,.30*mh)) if S>0 else .02*mh*1.16
                    end=nt+20; nt=nt+2 if up else None
                if S and e[0]>end: S=0
                y=e[4]; t=e[0]-x[1]
                if e[2:4]==('metrics','aura'):
                    (au.discard if y['what']=='remove' else au.add)(y.get('spell'))
                    if y.get('spell')==432496:
                        if y['what']=='remove': up=False; nt=None
                        else: S=max(S,min(S+.15*mh,.30*mh)) if S>0 else .15*mh*1.16; end=e[0]+20; up=True; nt=e[0]+2
                elif e[2:4]==('damage','taken'):
                    mh=y['max_hp'] or mh
                    old=sum(int(a.split(':')[1]) for a in str(y.get('absorbs') or '').split(',') if a.startswith('432607:'))
                    left=old+y['health_removed']+(y.get('overkill') or 0)
                    if y['spell']==1297793 and t>0: H.append((t,left/(.77 if 498 in au else 1),642 in au or 'mmun' in str(y.get('outcome')),(y['hp']+y['health_removed'])/mh,S,498 in au,mh))
                    S-=min(S,left)
            med=st.median([h[1] for h in H if not h[2] and h[1]>0]) if [h for h in H if not h[2] and h[1]>0] else 330000
            i=0
            while i<len(H):
                g=[h for h in H if 0<=h[0]-H[i][0]<2.6]; i+=len(g)
                S=g[0][4]; hp=min(1,g[0][3]) if g[0][3]>0 else 1; low=hp
                for j,h in enumerate(g):
                    if j: hp=min(1,hp+.08)
                    dmg=(med if h[2] else h[1]); a=min(S,dmg); S-=a
                    if j==0 and False: pass
                    hp-=(dmg-a)/h[6]; low=min(low,hp)
                out.append((low,lab,P['s'],k,round(g[0][0]),'DS' if g[0][2] else 'DP' if g[0][5] else '-',round(g[0][4]/1000)))
cov=[o for o in out if o[5]!='-']
print('Onslaughts',len(out),'covered by an own defensive',len(cov))
print('under 10 % without it:',[o for o in cov if o[0]<.1]); print('all under 10 %',sum(o[0]<.1 for o in out),'at or under 0',sum(o[0]<=0 for o in out))
print('lowest health without a defensive, sorted',[round(o[0],2) for o in sorted(out)][:20])
