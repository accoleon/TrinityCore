# Replays Holy Bulwark's absorb (432607) on the healer over each recorded Nalorakk pull with the logged rule: 15 % of maximum health on landing, 2 % more
# with each 2 s tick, to 30 %. Health before each hit is the recorded one, so what the shield saves at an earlier hit is not carried into it.
import sys; sys.path.insert(0,'/tmp/rc/ev/i1903qz/readers'); import mj
tot=C0=0; dead=[];
for d,lab in (('/tmp/rc/pz','qz'),('/tmp/rc/pr','qr')):
    for P in mj.load(d):
        hl=[g for g,s in P['mem'].items() if s=='Holy'][0]
        for n,x in enumerate([x for x in P["enc"] if x[0]=="Nalorakk"],1):
            S=0.; nt=None; up=False; end=0; bonus=1.16; mh=964000
            for e in P['ev']:
                if e[1]!=hl or e[0]>x[2]+1: continue
                while nt is not None and nt<=e[0]:
                    S=max(S,min(S+.02*mh,.30*mh)) if S>0 else .02*mh*bonus
                    end=nt+20; nt=nt+2 if up else None
                if S and e[0]>end: S=0
                if e[2:4]==('metrics','aura') and e[4].get('spell')==432496:
                    if e[4]['what']=='remove': up=False; nt=None
                    else:
                        S=max(S,min(S+.15*mh,.30*mh)) if S>0 else .15*mh*bonus
                        end=e[0]+20; up=True; nt=e[0]+2
                elif e[2:4]==('damage','taken'):
                    y=e[4]; mh=y['max_hp'] or mh
                    old=sum(int(a.split(':')[1]) for a in str(y.get('absorbs') or '').split(',') if a.startswith('432607:'))
                    ov=y.get('overkill') or 0
                    left=old+y['health_removed']+ov
                    new=min(S,left); S-=new; t=e[0]-x[1]
                    if t>0 and (y['spell']==1242887 or y['killed']):
                        before=y['hp']+y['health_removed']
                        lost=left-new
                        r=(lab,P['s'],n,round(t),y['spell'],'orig',y['original']//1000,'hp before',before//1000,'bulwark',old//1000,'->',int(new//1000),'recorded',('DIED by %dk'%(ov//1000)) if y['killed'] else 'lived','replay','dies by %dk'%((lost-before)//1000) if lost>=before else 'LIVES %d%%'%(100*(before-lost)/mh))
                        print(*r)
                    if y['killed']: S=0; up=False; nt=None
