"""Hit size of every creature ability in The Den of Nalorakk: retail (54 Warcraft Logs runs) against ours before and after this set's changes.

The logged unmitigatedAmount is the hit before the target's armor, Versatility, damage reduction, Stagger and shields. It still holds the
damage-done debuffs players keep on the creature; they are removed here, per run:
  P  party-wide debuff: the mode of the non-tank hits of three 4-point spells (1309964, 1241464, 1238725) over 4 x UNIT
  T  the tank's own debuff: the tank's hits of the shared abilities over the others' hits of the same abilities
Units without such debuffs (NODEBUFF) keep the logged amount. Base = amount / level multiplier / affix / P / T: the hit at a +1 keystone.
Ours: base points x UNIT x affix; melee: DamageModifier x 1.25 x CreatureAutoAttackDps x swing time x affix.
Usage: retail_base.py RETAIL.json (retail_hits.py)  -> markdown table; --runs prints P and T per run"""
import json,sys,statistics as st
from collections import defaultdict,Counter
MODS=1.9392999410629272*1.621000051498413              # ExpectedStatMod 280 and 448 of ContentTuning 1279 at milestone season 106
UNIT=308506.65625*MODS/100; DPS=6855.703125*MODS       # per effect base point; per second of swing time
def lvl(k): return 1+round((1.07**(min(k,10)-1)*1.1**max(k-10,0)-1)*100)/100
BOSS={241812,244100,246404}; MINION={244759,244696,246409,0}; LEVEL_ONLY={248666}
NODEBUFF={248666,272074,245148,244759,244696,246409,0}  # 0: the Echo of Nalorakk's Spectral Slash
def aff(g,k,minion_fort=False,magma_fort=False):
    ty=k==7 or k>=10; fo=k in(8,9) or k>=10
    if g in BOSS: return 1.15 if ty else 1.
    if g in MINION and not minion_fort: return 1.15 if ty else 1.
    if g in LEVEL_ONLY and not magma_fort: return 1.
    return 1.2 if fo else 1.
# ability: (hit base points, tick base points), Mythic Keystone row
BP={1234681:(17,3),1235125:(17,3),1234734:(10,0),1234846:(0,2),1235405:(0,2),1235129:(50,0),1245593:(15,0),1297699:(4,0),1297701:(0,8),1241214:(12,0),1238439:(0,3.5),1238725:(4,0),
 1240280:(40,0),1241464:(0,4),1265400:(7,0),1239871:(5,0),1296519:(2.5,0),1309964:(0,4),1235549:(0,7),1235635:(35,0),1235658:(4,0),1235795:(40,0),1236289:(0,20),1297749:(0,15),1235641:(15,0),
 1235829:(10,0),1263590:(6,0),1263597:(16,0),1247366:(12,0),1247367:(0,16),1290205:(12,0),1309931:(5,0),1246687:(12,0),1297778:(20,0),1246825:(3.75,0),1246847:(20,0),1246957:(10,3),1247030:(35,0),
 1242887:(20,0),1243408:(7,0),1297793:(32.5,0),1297797:(80,0),1255577:(0,8),1262253:(15,0)}
NAME={1:'Melee',1311572:'Melee (rider)',1234681:'Ravenous Bellow',1235125:'Hearty Bellow',1234734:'Spoiled Supplies',1234846:'Toxic Spores',1235405:'Bonespiked',1235129:'Bonespike Slam',1245593:'Putrid Burst',1297699:'Rotten Supplies',1297701:'Rotten Ground',
 1241214:'Earth Bolt',1238439:'Razor Dive',1238725:'Feast of Misery',1240280:'Pulverize',1241464:'Glacial Tomb',1265400:'Frostbite',1239871:'Cryo Surge',1296519:'Rumbling Ward',1309964:'Harsh Winter',1235549:'Glacial Torment',
 1235635:'Raging Squall',1235658:'Frozen Tempest',1235795:'Shattering Frostspike',1236289:"Blizzard's Wrath",1297749:'Frozen Tempest outside the eye',1235641:'Raging Squall touch',1235829:"Winter's Shroud",1263590:'Rimeshatter',
 1263597:'Rime Detonation',1247366:'Earthquake',1247367:'Earthquake (ground)',1290205:'Lightning Bolt (Nanea)',1309931:'Volatile Flames',1246687:'Lightning Bolt',1297778:'Arc Lightning',1246825:'Searing Magma',1246847:'Shoot',1246957:'Primal Echo',
 1247030:'Poison Spear Volley',1242887:'Echoing Maul',1243408:'Echoing Fury',1297793:'Overwhelming Onslaught',1297797:'Forceful Slam',1255577:'Spectral Slash',1262253:'Demoralizing Scream'}
# melee: retail modifier, DamageModifier x swing seconds before, after (x 1.25 = modifier x swing time)
ME={241808:(5,4.48,4),241809:(1.5,1.43,1.2),241812:(7,6.05,5.6),241813:(3,2.67,2.4),241814:(3,2.73,2.4),241816:(3,2.69,2.4),245752:(3,2.69,2.4),241869:(7,6.52,5.6),244100:(7,6.34,5.6),241872:(4,3.63,3.2),241874:(2,1.81,1.6),
 241876:(3,2.77,2.4),241911:(3,2.73,2.4),245190:(3,2.49,2.4),245143:(3,2.74,2.4),244889:(5,2.68,4),245855:(5,4.63,4),245139:(2.5,2.28,2),245148:(2.5,2.4,2),245146:(3.5,3.08,2.8),246404:(8,7.43,6.4)}
DUAL={241812,245143}
d=json.load(open(sys.argv[1]));N=d['names']; runs=defaultdict(list)
for r in d['rows']: runs[(r[0],r[1])].append(r)
SH={1309964,1241464,1296519,1238725,1235658,1239871}; ONE={1309964,1241464,1238725}
A=defaultdict(list);E=Counter();U=defaultdict(set);HT=Counter()
def low(g,k): return .95 if k<=5 and g not in BOSS and g not in MINION else 1.
for (k,c),R in sorted(runs.items()):
    tank=Counter(r[11] for r in R if r[3]==1 and r[16]).most_common(1)[0][0]
    P=Counter(round(r[4]/lvl(k)/aff(r[2],k)/low(r[2],k)/4/UNIT,3) for r in R if r[3] in ONE and r[4] and r[8]==1 and r[16] and r[11]!=tank).most_common(1)[0][0]
    q=[]
    for s in SH:
        a,b=([r[4] for r in R if r[3]==s and r[4] and r[8]==1 and r[16] and (r[11]==tank)==t] for t in(True,False))
        if len(a)>3 and len(b)>3: q.append(st.median(a)/st.median(b))
    T=st.median(q)
    if '--runs' in sys.argv: print('+%d %s P %.3f T %.3f'%(k,c,P,T))
    for r in R:
        g,s=r[2],r[3]
        if not r[16] or (s not in BP and s not in(1,1311572)): continue
        if s in(1,1311572) and g not in ME: continue
        if s==1242887: g=246404
        if g==0 and s==1242887: g=246404
        key=(g,s,r[9]); E[key]+=1; U[key].add(c)
        if not r[4] or r[8]!=1: continue
        f=1 if g in NODEBUFF else P*(T if r[11]==tank else 1)
        x=r[4]/lvl(k)/aff(g,k)/f/low(g,k)
        if s in(1,1311572):
            exp=ME[g][0]*2*DPS; hand='off' if g in DUAL and x<.75*exp else 'main'
            if hand=='off': E[key]-=1; key=(g,s,'off'); E[key]+=1; U[key].add(c)
        else:
            exp=BP[s][r[9]]*UNIT
            if s in(1234846,1238439,1246957) and exp: x/=max(1,round(x/exp))
        A[key].append(x)
def q(v,p): v=sorted(v); return v[int(p*(len(v)-1))]
rows=[]
for key,v in A.items():
    g,s,t=key
    off=.5 if t=='off' else 1
    k24=lvl(24)
    if s in(1,1311572):
        mod,b,a=ME[g]
        core=[x for x in v if abs(x/(mod*2*DPS*off)-1)<.12]; med=st.median(core) if core else st.median(v)
        before=b*1.25*2*DPS*(off if g!=241812 else 1)*(2 if g==241812 else 1)*aff(g,24); after=a*1.25*2*DPS*off*aff(g,24)
        if g==241812: before=12.1*1.25*DPS*aff(g,24)
    else:
        b=BP[s][t]
        if not b: continue
        med=st.median(v); after=b*UNIT*aff(g,24); before=b*UNIT*aff(g,24,True,True)
        if s==1262253: before=b*UNIT/k24
    ret=med*aff(g,24)*k24; before*=k24; after*=k24; core=v if s not in(1,1311572) else core
    rows.append((abs(before-ret)*E[key]/len(runs),g,s,t,E[key],len(v),len(U[key]),q(core,.1)/med,q(core,.9)/med,ret,before,after))
rows.sort(reverse=True)
if '--runs' not in sys.argv:
    print('| creature | ability | events | full hits | runs | retail p10-p90 | retail +24 | ours before | ratio | ours after | ratio | difference per run before |\n|---|---|---|---|---|---|---|---|---|---|---|---|')
    for w,g,s,t,e,n,u,a,b,ret,bf,af in rows:
        what=NAME[s]+(' (off hand)' if t=='off' else '' if s in(1,1311572) else (' %d %s'%(s,'tick' if t else 'hit')))
        print('| %s %s | %s | %d | %d | %d | %.2f-%.2f | %dk | %dk | %.2f | %dk | %.2f | %+.1fM |'%(N.get(str(g),'(player-sourced)') if g else 'Echo of Nalorakk',g or 247301,what,e,n,u,a,b,ret/1e3,bf/1e3,bf/ret,af/1e3,af/ret,(1 if bf>ret else -1)*w/1e6))
