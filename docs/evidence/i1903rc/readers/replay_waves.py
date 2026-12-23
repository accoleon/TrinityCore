# Replays every recorded 1242887 on the healer with the new rules together. Holy Bulwark's absorb follows the logged rule over the recorded landings; Divine Protection
# (0.77 of the hit, 42 s) and Divine Shield (the whole hit, 210 s) are given to the marks by hand as the plan does (Divine Protection first, then Divine Shield), as no
# Onslaught takes them; the health the healer lost to its own Blessing of Sacrifice within 1 s of the hit is given back.
# With wave times as the argument the Soulcoil Barrier trinket (380k on every member, 120 s) stands at those waves.
# A second argument names the only waves Divine Shield is used at.
# Not modelled: other members' choices, and what the changed fight would draw. Aura Mastery and the trinket stay as recorded.
import sys; sys.path.insert(0,'/tmp/rc/ev/i1903qz/readers'); import mj
import itertools
TRK=[float(a) for a in sys.argv[1].split(',')] if len(sys.argv)>1 else []
DSW=[float(a) for a in sys.argv[2].split(',')] if len(sys.argv)>2 else None
DP=.77; n=died=dies=0; both=[]
for d,lab in (('/tmp/rc/pz','qz'),('/tmp/rc/pr','qr')):
    for P in mj.load(d):
        hl=[g for g,s in P['mem'].items() if s=='Holy'][0]
        for k,x in enumerate([x for x in P["enc"] if x[0]=="Nalorakk"],1):
            S=0.; nt=None; up=False; end=0; mh=964000; dpr=dsr=-99; au=set(); sac=[]
            E=[e for e in P['ev'] if e[1]==hl and e[0]<=x[2]+1]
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
                    if y['spell']==6940: sac.append((t,y['health_removed']))
                    if y['spell']==1242887 and t>0:
                        n+=1; had=498 in au or any(f[2:4]==('metrics','aura') and f[4].get('spell')==498 and f[4]['what']=='remove' and abs(f[0]-e[0])<.05 for f in E[max(0,i-12):i+12])
                        raw=left/DP if had else left
                        before=y['hp']+y['health_removed']+sum(a for u,a in sac if 0<=t-u<1)
                        if 642 in au: use='DS(rec)'; dmg=0
                        elif t>=dpr: use='DP'; dmg=raw*DP; dpr=t+42-1.5
                        elif t>=dsr and (DSW is None or any(abs(t-w)<4 for w in DSW)): use='DS'; dmg=0; dsr=t+210
                        else: use='-'; dmg=raw
                        tr=380e3 if any(abs(t-w)<4 for w in TRK) else 0
                        took=min(S,max(0,dmg-tr)); lost=max(0,dmg-tr-took)
                        rec='DIED' if y['killed'] else 'lived'; new='dies' if lost>=before else 'lives'
                        died+=y['killed']; dies+=new=='dies'
                        print(lab,P['s'],k,f"{t:.0f}",'recorded',rec,'DP' if had else 'no DP','| replay',use,'bulwark',int(took//1000),'left',int((before-lost)*100//mh),'%',new)
                        if 642 in au: pass
                    S-=min(S,left)
                    if y['killed']: S=0; up=False; nt=None; au.clear()
print('waves',n,'recorded deaths',died,'replayed deaths',dies)
