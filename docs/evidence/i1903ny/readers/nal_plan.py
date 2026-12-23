"""Nalorakk in the logs: at each cast his health, his and the tank's place, the party's distance; the party's cooldowns around each cast."""
from logs import *
import collections, statistics as st
N={1242860:"Maul",1297792:"Onslaught",1297797:"Slam",1243011:"Fury"}
CD={98008:"SpiritLink",108280:"HealingTide",114052:"Ascendance",31821:"AuraMastery",31884:"AvengingWrath",216331:"AvengingCrusader",97462:"RallyingCry",51052:"AMZ",
 6940:"BoSacrifice",633:"LayOnHands",1022:"BoProtection",196718:"Darkness",15286:"VampiricEmbrace",62618:"Barrier",33206:"PainSupp",116849:"LifeCocoon",115310:"Revival",388615:"Restoral",
 32182:"Heroism",2825:"Bloodlust",80353:"TimeWarp",1160:"DemoShout",207167:"BlindingSleet",
 48792:"IBF",55233:"VampBlood",48707:"AMS",49028:"DRW",194679:"RuneTap",219809:"Tombstone",115203:"FortBrew",322507:"CelestialBrew",1241059:"CelestialInfusion",132578:"Niuzao",122783:"DiffuseMagic",122278:"DampenHarm",
 31850:"ArdentDefender",86659:"GuardianAncientKings",642:"DivineShield",498:"DivineProt",403876:"DivineProt",
 22812:"Barkskin",61336:"SurvivalInstincts",22842:"FrenziedRegen",200851:"RageSleeper",102558:"Incarnation",
 118038:"DieBySword",184364:"EnragedRegen",23920:"SpellReflect",31224:"Cloak",5277:"Evasion",1966:"Feint",185311:"CrimsonVial",108271:"AstralShift",
 198103:"EarthElemental",207399:"AncestralProt",192077:"WindRush",212048:"x",740:"Tranquility",363534:"Rewind",374227:"Zephyr",198838:"EarthenWall",1236994:"Potion",241308:"Potion",241304:"HealPotion",1234768:"HealPotion"}
sel=set(map(int,sys.argv[1:])) or {r for r,k in RUNS.items() if k>=22}
for r,k,f in runs(sel):
    ac,_=f.master(); ids={i for i,a in ac.items() if a.get("gameID")==246404}
    pos=f.positions()
    for p in pulls(f,"Nalorakk"):
        lo,hi=p["fight_start_s"],p["fight_end_s"]
        print(f"== {r} +{k} kill {hi-lo:.0f} s")
        pl={}
        for i,a in ac.items():
            if a.get("type")=="Player" and any(str(i)==kk.split('.')[0] for kk in pos): pl[i]=a
        def at(i,t,w=1.6):
            b=None
            for kk,v in pos.items():
                if kk.split('.')[0]!=str(i): continue
                for x in v:
                    if abs(x[0]-t)<=w and (b is None or abs(x[0]-t)<abs(b[0]-t)): b=x
            return b
        cds=[]
        for e in f.events("Casts","Friendlies",lo-6,hi):
            if e["type"]=="cast" and e["abilityGameID"] in CD: cds.append((f.fs(e['timestamp'])-lo,CD[e['abilityGameID']],(ac.get(e['sourceID']) or {}).get('subType','?')))
        if not getattr(sys,'_shown',0): print("position row",next(iter(pos.values()))[0]); sys._shown=1
        ev=[(f.fs(e['timestamp']),N[e['abilityGameID']]) for e in f.events("Casts","Enemies",lo-1,hi) if e.get("sourceID") in ids and e["abilityGameID"] in N and (e["type"]=="begincast" or e["abilityGameID"]==1243011)]
        ev=sorted(ev)
        for n,(t,nm) in enumerate(ev):
            end=ev[n+1][0] if n+1<len(ev) else hi
            b=next((q for q in (at(i,t,3) for i in ids) if q),None)
            ds=[]
            if b:
                for i in pl:
                    q=at(i,t+ (8 if nm=="Onslaught" else 3))
                    if q: ds.append((round(((q[1]-b[1])**2+(q[2]-b[2])**2)**.5,1),pl[i].get('subType','?')[:5]))
            print(f"{t-lo:6.1f} {nm:9}",f"hp {100*b[4]/max(b[5],1):4.0f}% at ({b[1]:.0f},{b[2]:.0f})" if b else "no position",'dist',sorted(ds),'|',' '.join(f"{c}:{s[:4]}@{x-(t-lo):+.0f}" for x,c,s in cds if (t-lo)-0.01<=x<end-lo) )
