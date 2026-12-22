"""Damage a second each fix gives in the clean part of our stands; the first three stands tune (T), the last two judge (J).
off hand: extra off-hand swings (free rate over the locked rate at the swing speed measured in the stand) x the damage a white swing brings with its Blade Flurry copies, half to all of it.
reach: seconds of a gap in which the target is out of reach and the tank stands within 8 yd (reader reach.py: Outlaw 26 of 40, Arms 11 of 23, Feral 6.5 of 9), at the dealer's own damage a living second outside gaps x 0.5 to 0.9 (white swings and strikes reach fewer enemies than the target's pack).
soothe: a global cooldown a Soothe left out, at the damage of the average cast x 0.6 to 1."""
from common import *; from clean import window,causes
S=[s for s in ours() if window(s)]
share={'Outlaw':26/40,'Arms':11/23,'Feral':6.5/9}
for tag,G in(('T',S[:3]),('J',S[3:])):
    for sp in('Arms','Feral','Outlaw'):
        lo=hi=0;base=0;sec=0;det=C.Counter()
        for s in G:
            w=window(s); p=[q for q,v in s['who'].items() if v==sp][0]
            liv=sum(alive(s,p,q/10) for q in range(int(w[0]*10),int(w[1]*10)))/10; sec+=liv
            D=[r for r in s['D'] if r[1]==p and w[0]<=r[0]<w[1]]; dmg=sum(r[4] for r in D); base+=dmg
            T,O,L=causes(s,sp); out=sum(ex for _,rel,ex,k,_,_ in L if 'out of reach: yes' in k or k in('target out of reach','walk to a new target')) if L and len(L[0])==6 else sum(r[2] for r in L if 'out of reach: yes' in r[3] or r[3] in('target out of reach','walk to a new target'))
            rate=dmg/max(1,liv-out); g=out*share[sp]; det['reach s']+=g
            lo+=g*rate*.5; hi+=g*rate*.9
            if sp=='Outlaw':
                W=[r for r in D if r[6]]; copies=sum(r[4] for r in D if r[2]==22482)
                wd=sum(r[4] for r in W); non=sum(r[4] for r in D if r[2]!=22482); wf=wd+copies*wd/max(1,non)
                det['white k']+=wf/1e3
                # at 1.9 to 4 times haste the locked main hand keeps .90-.97 and the off hand .69 and up of the free rate (lock.py): 5 to 16 percent more white damage
                lo+=wf*.05; hi+=wf*.16; det['off lo']+=wf*.05/1e3; det['off hi']+=wf*.16/1e3
            if sp=='Feral':
                c=[x for x in s['P'] if x[1]==p and w[0]<=x[0]<w[1] and x[3] not in OFF]; n=sum(x[3]=='Soothe' for x in c); per=dmg/max(1,len(c)); lo+=n*per*.6; hi+=n*per; det['soothe']+=n
        print(tag,sp,'dps %.0fk'%(base/sec/1e3),'gain +%.0fk to +%.0fk (%.1f%% to %.1f%%)'%(lo/sec/1e3,hi/sec/1e3,100*lo/base,100*hi/base),{k:round(v,1) for k,v in det.items()})
