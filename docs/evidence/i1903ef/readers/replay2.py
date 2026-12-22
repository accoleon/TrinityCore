"""What the new rows would have changed before each logged Feast of Misery, and the deaths it leaves.
A. Vigor: the window opens 6.9 s before the first tick (measured: `tl.py`, the timeline lists the cast 5.9 s before its end). The
   healer's logged casts from then on are its free global cooldowns. A member counts as reached when the healer is within 40 yd, casts at
   least one spell of the window that the new rows displace (damage, totems, Unleash Life, any heal), and ends it 0.2 s before the tick.
B. The curse stacks of `cursesim.py`: a member's stacks times the ratio the replay with the changed dispel order gives.
C. Deaths: each logged Feast replayed as `i1903dy/readers/replay.py` does, health raised by 10 percent of the member's maximum where A gives
   Vigor to a member without it. No extra healing is counted, nor what the displaced spells did."""
import pickle,collections,cursesim as C
S=C.S
def noav(z): s=C.stacks(z['m1']); return s is not None and not s[1]
DMG={188443,188196,470411,51505}; HEALS={1064,61295,77472}
F=collections.defaultdict(list)
for z in S: F[(z['set'],z['run'],z['party'],z['t0'])].append(z)
tot=collections.Counter(); newav=set(); ch=0; free=0
for k,v in F.items():
    cs=[c for c in v[0]['casts'] if -6.9<=c[0]<0]; ok=[c for c in cs if c[0]<=-1.9]; d=[c for c in cs if c[1] in DMG]
    tot['Feasts']+=1; tot['damage casts in the window']+=len(d); tot['damage casts during the ticks']+=sum(c[1] in DMG and 0<=c[0]<=4 for c in v[0]['casts']); tot['window casts']+=len(cs)
    N=[z for z in v if noav(z)]; tot['members without Vigor']+=len(N)
    if N: tot['Feasts with such a member']+=1
    if N and ok:
        tot['answered Feasts']+=1; tot['answered in place of a damage spell']+=any(c[1] in DMG for c in ok)
        for z in N:
            if (z['dist'] or 0)<=40: newav.add((k,z['g'])); tot['members given Vigor']+=1; tot['their logged deaths']+=z['dead']
print(dict(tot))
src=open('replay.py').read()
src=src.replace("S=0; lowest=1;","S=VIG(k,x)*M; VS=S; lowest=1;").replace("S=max(0,min(S,(p['max_hp'] or M)-p['hp']))if not p['killed'] else S","S=max(VS,min(S,(p['max_hp'] or M)+VS-p['hp'])) if not p['killed'] else S").replace("h=min(p['max_hp'] or M,","h=min((p['max_hp'] or M)+VS,")
m1={(z['set'],z['run'],z['party'],z['g'],z['t0']):z['m1'] for z in S}
def vig(on): return (lambda k,x: .1*(C.stacks(m1.get((k[0],k[1],k[2],x['g'],x['t0']))) and 1-.15*C.stacks(m1[(k[0],k[1],k[2],x['g'],x['t0'])])[0] or 1) if on and ((k[0],k[1],k[2],x['t0']),x['g']) in newav else 0)
for lab,on in(('without the new rows',0),('with Vigor on every reached member',1)):
    ns={'__name__':'x','VIG':vig(on)}; exec(src,ns)
    for name,a in(('as logged',(0,0,0)),('all three of i1903dy',(1,1,1))):
        n,dead,left,med,p10,_=ns['run'](lambda k:True,*a); print(f'{lab:36} {name:22} members {n} deaths {dead} -> {left} lowest median {med} p10 {p10}')
