# /// script
# requires-python = ">=3.12"
# dependencies = ["click>=8.5,<9"]
# ///
"""logov.py LOG...: every run of seconds in which a member (no tank) takes Razor Dive 1238439 and Feast of Misery 1238725 together, from the logs: health, standing auras, casts of all players 10 s before to 10 s after."""
import sys,importlib.util,importlib.machinery,json,subprocess,re,os
from collections import defaultdict
sys.dont_write_bytecode=True
R='/home/accoleon/wowmidnight/tools/mplus-compare/mplus-compare'
sys.path[:0]=['/home/accoleon/wowmidnight/tools/mplus-compare','/home/accoleon/wowmidnight/tools/lib']
l=importlib.machinery.SourceFileLoader('mpc',R); s=importlib.util.spec_from_loader('mpc',l); m=importlib.util.module_from_spec(s); sys.modules['mpc']=m; l.exec_module(m)
DIVE,FEAST=1238439,1238725
W='/home/accoleon/wowmidnight-runtime/i1903xm-work/'
NF=W+'names.json'; N=json.load(open(NF)) if os.path.exists(NF) else {}
def nm(i):
    i=str(i)
    if i not in N:
        o=subprocess.run(['/home/accoleon/wowmidnight/dev-tools/wowdb2/bin/wowdb2','get','SpellName','--id',i],capture_output=True,text=True).stdout
        x=re.search(r'^Name\s+(.+)$',o,re.M); N[i]=x.group(1).strip() if x else i
    return N[i]
# personal, external and party answers; self heals and consumables
DEF={108271:'AstralShift',198103:'EarthEle',114050:'Asc',108280:'HTT',98008:'SLT',5394:'HST',207399:'APT',498:'DivProt',642:'DivShield',6940:'BoSac',1022:'BoProt',633:'LoH',31821:'AuraMastery',
118038:'DiebySword',97462:'Rally',97463:'Rally',23920:'SpellReflect',190456:'IgnorePain',202168:'ImpVictory',34428:'VictoryRush',386208:'DefStance',5277:'Evasion',31224:'Cloak',185311:'CrimsonVial',1966:'Feint',
48792:'IBF',48707:'AMS',51052:'AMZ',49039:'Lichborne',55233:'VampBlood',49028:'DRW',22812:'Barkskin',61336:'SurvInst',102342:'Ironbark',22842:'FrenziedRegen',108238:'Renewal',47788:'GuardSpirit',33206:'PainSupp',19236:'DesperatePrayer',47585:'Dispersion',
45438:'IceBlock',235450:'PrismBarr',11426:'IceBarr',342245:'AlterTime',55342:'MirrorImage',186265:'Turtle',264735:'SurvFittest',109304:'Exhilaration',104773:'UnendRes',108416:'DarkPact',6262:'Healthstone',198589:'Blur',196718:'Darkness',363916:'ObsidianScales',374348:'RenewingBlaze',374227:'Zephyr',
122470:'Karma',115203:'FortBrew',122783:'DiffuseMagic',116849:'LifeCocoon',974:'EarthShield',20473:'HolyShock',85673:'WoG'}
st=defaultdict(lambda:[0,0,0]);allruns=[]
for k in sys.argv[1:]:
    try:
        ref=m.resolve_ref(k,m.WclCache(m.runtime_root()/'cache'/'warcraftlogs')); pl=ref.players(); lv=ref.record.get('mythic_level')
        ev=ref.events('DamageTaken','Friendlies',0,420); ca=ref.events('Casts','Friendlies',0,420,check=False)+ref.events('Healing','Friendlies',0,1,check=False)*0
        en=ref.events('Casts','Enemies',0,420,check=False)
    except BaseException as x: print(k,'FAIL',str(x)[:100]); continue
    if (lv or 0)<18: print(k,'level',lv); continue
    hits=defaultdict(list)
    for e in ev:
        if e['type']=='damage' and e.get('targetID') in pl: hits[e['targetID']].append((ref.fs(e['timestamp']),e['abilityGameID'],e.get('amount',0)+e.get('absorbed',0),e.get('hitPoints'),e.get('maxHitPoints') or 1,e.get('buffs','')))
    casts=sorted((ref.fs(e['timestamp']),e['sourceID'],e.get('targetID'),e['abilityGameID']) for e in ca if e['type']=='cast' and e['sourceID'] in pl)
    print(f"\n=== {k} +{lv}: feast casts {sum(1 for e in en if e['abilityGameID']==1238687 and e['type']=='cast')} begun {sum(1 for e in en if e['abilityGameID']==1238687 and e['type']=='begincast')}; party {[p['spec'] for p in pl.values()]}")
    for w,hs in hits.items():
        d=defaultdict(set)
        for h in hs:
            if h[1] in (DIVE,FEAST): d[int(h[0])].add(h[1])
        secs=sorted(t for t,v in d.items() if len(v)==2)
        if not secs or pl[w]['role']=='tank': continue
        runs=[[secs[0],secs[0]]]
        for t in secs[1:]:
            if t-runs[-1][1]<=2: runs[-1][1]=t
            else: runs.append([t,t])
        for a,b in runs:
            w10=[h for h in hs if a-1<=h[0]<=b+2 and h[3] is not None]; lo=min((100*h[3]/h[4] for h in w10),default=None)
            at=[h for h in hs if a-6<=h[0]<a and h[3] is not None]; h0=100*at[-1][3]/at[-1][4] if at else 100
            up=set()
            for h in hs:
                if a<=h[0]<=b+1:
                    for x in h[5].split('.'):
                        if x and int(x) in DEF and int(x) not in (974,190456): up.add(DEF[int(x)])
            own=[(round(t-a,1),DEF[s]) for t,q,g,s in casts if q==w and s in DEF and s not in(20473,85673) and a-13<=t<=b+4]
            oth=[(round(t-a,1),pl[q]['spec'].split('-')[1][:5],DEF.get(s) or nm(s)) for t,q,g,s in casts if q!=w and g==w and a-4<=t<=b+4]
            print(f"{a}-{b} {pl[w]['spec']} hp0 {h0:.0f} low {lo and round(lo)} k/s {sum(h[2] for h in hs if a<=h[0]<b+1)/(b+1-a)/1000:.0f} up {sorted(up)} own {own} on it {oth[:9]}")
            allruns.append((k,a,b,pl[w]['spec'],h0,lo,len(up)))
            q=st[pl[w]['spec']]; q[0]+=1; q[1]+=bool(up); q[2]+=b-a+1
json.dump(N,open(NF,'w'))
print('\nspec: overlaps, with a defensive or external up, seconds'); [print(' ',k,v) for k,v in sorted(st.items())]
import statistics as S
print('all',len(allruns),'covered',sum(1 for r in allruns if r[6]),'low median',S.median([r[5] for r in allruns if r[5] is not None]),'under 25:',sum(1 for r in allruns if r[5] is not None and r[5]<25), 'uncovered hp0', sorted(round(r[4]) for r in allruns if not r[6]))
