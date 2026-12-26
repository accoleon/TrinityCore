"""party.py FILE.sqlite...: the party's side of the second gather, from 2 s before its first effigy to 25 s after: damage to creatures (in creature healths struck: millions), creatures in the fight,
control casts, defensives and group cooldowns, and what each non-tank member loses; both sides."""
from hunger import *
CTRL={408:'Kidney Shot',46968:'Shockwave',107570:'Storm Bolt',5246:'Intimidating Shout',192058:'Capacitor Totem',51490:'Thunderstorm',108199:'Gorefiend\'s Grasp',49576:'Death Grip',207167:'Blinding Sleet',221562:'Asphyxiate',853:'Hammer of Justice',115750:'Blinding Light',2094:'Blind',1776:'Gouge',30283:'Shadowfury',99:'Incapacitating Roar',132469:'Typhoon',61391:'Typhoon',179057:'Chaos Nova',119381:'Leg Sweep',5211:'Mighty Bash',102793:'Ursol\'s Vortex',61336:'x',207684:'Sigil of Misery',202138:'Sigil of Chains',197214:'Sundering',51485:'Earthgrab',2484:'Earthbind'}
DEF={108271:'Astral Shift',498:'Divine Protection',642:'Divine Shield',5277:'Evasion',31224:'Cloak',1966:'Feint',118038:'Die by the Sword',97462:'Rallying Cry',31821:'Aura Mastery',51052:'Anti-Magic Zone',6940:'Blessing of Sacrifice',1022:'Blessing of Protection',633:'Lay on Hands',198103:'Earth Elemental',98008:'Spirit Link',108280:'Healing Tide',31884:'Avenging Wrath',375576:'Divine Toll',114052:'Ascendance',190456:'Ignore Pain',23920:'Spell Reflection',185311:'Crimson Vial',55342:'Mirror Image',45438:'Ice Block',108238:'Renewal',22812:'Barkskin',148039:'Barrier of Faith'}
def casts(K):
    if 'casts' in K: return [(x[0],x[1],x[2]) for x in K['casts']]
    s=set();out=[]
    for t,g,f,ty,d in K['ev']:
        if f=='rotation' and ty in('cast_verified','cast_unverified') or f=='cooldown' and ty=='cast':
            sp=d.get('spell')
            if sp and not any(abs(t-a)<1 and b==g and c==sp for a,b,c in out[-12:]): out.append((t,g,sp))
    return out
def row(n,L):
    A=C.Counter();B=C.Counter();dmg=[];cr=[];loss=[];low=[];N=0
    for K in L:
        E=[e for e in extra(K)[0] if e[0]>90 and (e[2] or 0)-e[0]>2]
        if not E: continue
        N+=1;a=E[0][0]-2;b=a+27
        for t,g,s in casts(K):
            if a<=t<=b:
                if s in CTRL: A[CTRL[s]]+=1
                if s in DEF: B[DEF[s]]+=1
        d=[x for x in K['dealt'] if a+2<=x[0]<=a+22];dmg.append(sum(x[5] for x in d)/1e6);cr.append(len({x[2] for x in d}))
        for g in K['members']:
            if K['members'][g][2]=='tank': continue
            z=[x for x in K['taken'] if x[1]==g and a<=x[0]<=b and x[9]];loss.append(sum(x[5]/x[9] for x in z))
            h=[p[3]/p[4] for p in K['pos'].get(g,()) if a<=p[0]<=b and p[4]]+[x[8]/x[9] for x in z if x[8] is not None];low.append(min(h,default=1))
    T=lambda c:', '.join(f'{k} {v/N:.2f}' for k,v in c.most_common(14))
    print(f"{n}: {N} parties | damage in 20 s {q(dmg):.0f} M on {q(cr)} creatures | a member loses in 27 s, share of maximum: median {q(loss):.0%} p90 {q(loss,.9):.0%}; its lowest health: median {q(low):.0%} p10 {q(low,.1):.0%}, below 25% {sum(l<.25 for l in low)/N:.2f} a party\n    control a party: {T(A)}\n    defensives, group cooldowns: {T(B)}")
L=[K for K in map(log,[r for r in RUNS if r not in('22759760','27702609')]) if K['level']>=18]
row('logs +18 and above',L);row('logs +20 to +22',[K for K in L if K['level']<=22 and K['level']>=20]);row('log 22980036',[K for K in L if K['route']=='22980036'])
for f in sys.argv[1:]: row(f,keys(f))
