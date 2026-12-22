import json,glob,collections
P='/home/accoleon/wowmidnight-runtime/evidence/i1903dv/pos/'
import os
for f in sorted(glob.glob(P+'**/pos_*.json',recursive=True)):
    d=json.load(open(f)); 
    if d['level']<19: continue
    A={a['id']:a for a in d['actors']}; ab={a['gameID']:a['name'] for a in d['abilities']}; t0=d['t0_ms']
    pl=lambda i:(A.get(i) or {}); own=lambda i: pl(pl(i).get('petOwner') or i)
    print(f"\n+{d['level']} len {d['len_s']:.0f}")
    C={}
    for e in d['events']:
        t=(e['timestamp']-t0)/1000
        if e['dt']=='DamageDoneF' and pl(e.get('targetID')).get('name')=='Fractured Shivercore':
            k=(e['targetID'],e.get('targetInstance')); x=C.setdefault(k,[t,t,0,collections.Counter()]); x[1]=t; am=e.get('amount',0)+e.get('absorbed',0); x[2]+=am; x[3][own(e['sourceID']).get('subType')]+=am
    B=collections.Counter()
    for e in d['events']:
        if e['dt']=='DamageDoneF' and pl(e.get('targetID')).get('name')=='Sentinel of Winter': B[int((e['timestamp']-t0)/5000)]+=e.get('amount',0)
    for k,x in sorted(C.items(),key=lambda z:z[1][0]): print('  core',k[1],f"{x[0]:.1f}-{x[1]:.1f} {x[2]/1e6:.1f}M",{a:round(b/1e6,1) for a,b in x[3].most_common()})
    for e in d['events']:
        t=(e['timestamp']-t0)/1000
        if e['dt']=='InterruptsF' : print('    kick',round(t,1),pl(e['sourceID']).get('subType'),ab.get(e['abilityGameID']),'->',ab.get(e.get('extraAbilityGameID')),e.get('targetInstance'))
        if e['dt']=='CastsF' and e['type']=='cast' and ab.get(e['abilityGameID']) in('Bloodlust','Heroism','Time Warp','Fury of the Aspects','Primal Rage','Healing Tide Totem','Spirit Link Totem','Rallying Cry','Avatar','Bladestorm','Berserk','Adrenaline Rush','Weapons of Order','Darkness','Aura Mastery','Drums of Deathly Ferocity','Incarnation: Avatar of Ashamane','Colossus Smash','Killing Spree','Shadow Blades','Tranquility','Ascendance','Convoke the Spirits','Blade Flurry'): print('      cd',round(t,1),pl(e['sourceID']).get('subType'),ab.get(e['abilityGameID']))
