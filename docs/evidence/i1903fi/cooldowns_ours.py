import sys,collections,pickle
from pathlib import Path; sys.path[:0]=[str(Path(__file__).resolve().parent.parent/'i1903eu'),str(Path(__file__).resolve().parent)]
import ours_need as O
ids={97462:'Rallying Cry',108280:'Healing Tide',98008:'Spirit Link',115203:'Fortifying Brew',108271:'Astral Shift',22812:'Barkskin',61336:'Survival Instincts',31224:'Cloak',5277:'Evasion',1966:'Feint',118038:'Die by the Sword',132578:'Niuzao',1241059:'Celestial Infusion',119381:'Leg Sweep',46968:'Shockwave',192058:'Capacitor',114052:'Ascendance',107574:'Avatar',106951:'Berserk',102543:'Incarnation',13750:'Adrenaline Rush',185311:'Crimson Vial',108281:'Ancestral Guidance'}
C=collections.defaultdict(collections.Counter)
for k in O.SETS:
    for f in pickle.load(open(f"/tmp/fi/g_{k}.pkl","rb")):
        n=max(O.alive(f['life'],int(f['o']['fight_s'])+1) or [0]); b='7+' if n>=7 else '1-6'; C[b]['fights']+=1; C[b]['s']+=f['o']['fight_s']
        for t,m,s in f['casts']:
            if s in ids: C[b][ids[s]]+=1
for b,c in C.items(): print(b,c['fights'],round(c['s']),{k:round(v*60/c['s'],2) for k,v in c.most_common() if k not in('fights','s')},'casts a minute')
