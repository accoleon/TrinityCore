"""first20.py DB|log-ID ...: Nalorakk's first 20 s, a block a fight: damage in M on him and on the rest by 5 s, by member on the boss with the largest spells, and every major cooldown, potion and trinket from second -15 to 30."""
from opening import *
import re
LONG={"Shadow Blades","Shadow Dance","Symbols of Death","Secret Technique","Goremaw's Bite","Flagellation","Vanish","Avatar","Colossus Smash","Warbreaker","Bladestorm","Ravager","Recklessness","Champion's Spear","Demolish","Sweeping Strikes","Stormkeeper","Ascendance","Ancestral Swiftness","Fire Elemental","Primordial Wave","Nature's Swiftness","Dancing Rune Weapon","Abomination Limb","Gorefiend's Grasp","Avenging Wrath","Avenging Crusader","Divine Toll","Bloodlust","Heroism","Berserking","Fireblood","Blood Fury","Arcane Torrent","Metamorphosis","The Hunt","Eye Beam","Incarnation: Guardian of Ursoc","Arcane Surge","Touch of the Magi","Power Infusion","Pillar of Frost","Empower Rune Weapon","Leap","Shadowstep","Unleash Shield","Heroic Leap","Charge","Death Grip","Death's Advance","Bonestorm","Reaper's Mark"}
def major(n): return n in LONG or re.search('Potion|Light\'s|Potential|Trinket|Bloodlust|Heroism|Time Warp',str(n))
def fight(s,w,e,lab):
    a=w[0]; print('==',lab,'fight',round(w[1]-a)); D=C.defaultdict(C.Counter); X=[[0]*5,[0]*5]
    for d in s.dmg:
        if a-5<=d[0]<a+20:
            bo=s.ent.get(d[4])==e; X[0 if bo else 1][int((d[0]-a+5)//5)]+=d[3]/1e6
            if d[0]>=a: D[d[1],bo][nm(d[2],s)]+=d[3]/1e6
    print(' boss',' '.join(f'{x:.1f}' for x in X[0]),'| rest',' '.join(f'{x:.1f}' for x in X[1]))
    K=C.defaultdict(list)
    for c in s.casts:
        n=nm(c[2],s)
        if a-15<=c[0]<=a+30 and major(n): K[c[1]].append((round(c[0]-a),n))
    for q in sorted({k[0] for k in D}|set(K)):
        b,o=D[q,True],D[q,False]; print(f"  {q.split('-')[1][:9]:9} boss {sum(b.values()):5.1f} rest {sum(o.values()):5.1f} |",', '.join(f'{n} {v:.1f}' for n,v in b.most_common(4)),'|',', '.join(f'{t} {n}' for t,n in dict.fromkeys(K[q])))
for a in sys.argv[1:]:
    S=load_ours(a,None) if a.endswith('sqlite') else [load_ref(a)]
    for s in S:
        try: F=fights(s)
        except Exception as x: print(a,repr(x)); continue
        if 246404 in F: fight(s,F[246404],246404,a[-12:] if s.name=='log' else s.name+' '+str(s.route))
