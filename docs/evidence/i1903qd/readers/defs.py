import sys,collections as C,pickle;sys.path.insert(0,'readers')
from mj import load
D={48792:'Icebound',55233:'Vampiric',48707:'AMS',51052:'AMZ',49028:'DRW',49039:'Lichborne',642:'DivShield',498:'DivProt',403876:'DivProt',6940:'BoSac',633:'LoH',31821:'AuraMast',1022:'BoP',204018:'Spellward',31850:'AD',118038:'DbtS',97462:'Rally',23920:'Reflect',386208:'DefStance',202168:'ImpVict',190456:'IP',1966:'Feint',31224:'Cloak',5277:'Evasion',185311:'CrimsonVial',108271:'AstralShift',108270:'StoneBulwark',198103:'EarthEle',383013:'PCT',5394:'HST',108281:'AG',20594:'Stoneform',219809:'Tombstone',194679:'RuneTap',48743:'DeathPact',49998:'DS',114052:'x',216331:'AC',31884:'Wings',190784:'Steed'}
SK={49998,190784}
LOG=C.defaultdict(C.Counter);n=C.Counter()
for r in pickle.load(open('../../i1903nu/logs.pkl','rb')):
    ref=r['run']=='26968381'
    sup=[e['t'] for e in r['bcast'] if e['abilityGameID']==1234233 and e['type']=='cast']
    for s in sup:
        for g,sp in r['spec'].items():
            key=('ref' if ref else 'log',sp); n[key]+=1
            for e in r['cast']:
                if e['sourceID']==g and e['type']=='cast' and s-2<=e['t']<=s+6.2:
                    nm=D.get(e['abilityGameID']); 
                    if nm and e['abilityGameID'] not in SK: LOG[key][nm]+=1
                    elif r['ab'].get(e['abilityGameID']) in('Blessing of Protection','Cloak of Shadows','Feint','Astral Shift','Divine Shield','Divine Protection','Icebound Fortitude','Anti-Magic Shell','Anti-Magic Zone','Poison Cleansing Totem','Stone Bulwark Totem','Healthstone','Lay on Hands','Blessing of Sacrifice'): LOG[key][r['ab'][e['abilityGameID']]]+=1
for d in('no','po'):
  for P in load('../../i1903qc/work/'+d):
    if P['lv']!=24: continue
    m=P['mem']
    for nm,a,b,res,h,i in P['enc']:
        if 'Hoard' not in nm: continue
        sup=[]
        for e in P['ev']:
            if a<=e[0]<=b and e[2:4]==('damage','taken') and e[4]['spell']==1234734 and (not sup or e[0]-sup[-1]>12): sup.append(e[0]-1.4)
        for s in sup:
            dead={x[1] for x in P['ev'] if x[2:4]==('death','died') and a<=x[0]<=s}
            for g,sp in m.items():
                if g in dead: continue
                n[(d,sp)]+=1
                for e in P['ev']:
                    if e[1]==g and e[2:4]==('rotation','cast_verified') and s-2<=e[0]<=s+6.2 and e[4].get('spell') in D and e[4]['spell'] not in SK: LOG[(d,sp)][D[e[4]['spell']]]+=1
for k in sorted(LOG): print(k,'sets',n[k],{a:round(c/n[k],2) for a,c in LOG[k].most_common()})
