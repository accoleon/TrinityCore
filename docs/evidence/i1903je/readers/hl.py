"""hl.py WAVE.pkl...: per party and the reference: Feasts of Misery (second, size per member, removed), Razor Dives (second, member, size), group and defensive cooldowns, lowest health per member."""
import sys; sys.path.insert(0,'rd')
from common import *
from names import N as DB2
R=pickle.load(open('ref.pkl','rb')); AB=R['abil']; nm=lambda s: AB.get(s) or DB2(s) or str(s)
CD={"Healing Tide Totem","Spirit Link Totem","Ascendance","Astral Shift","Earth Elemental","Nature's Swiftness","Spiritwalker's Grace","Rallying Cry","Fortifying Brew","Celestial Infusion","Celestial Brew","Barkskin","Survival Instincts","Cloak of Shadows","Feint","Evasion","Crimson Vial","Die by the Sword","Ignore Pain","Stone Bulwark Totem","Heroism","Bloodlust","Unleash Life","Soulcoiler Ritual Vessel","Wind Rush Totem","Leg Sweep","Capacitor Totem","Heart of the Wild","Nature's Vigil","Tranquility","Demoralizing Shout","Spell Reflection","Bear Form","Frenzied Regeneration","Concentrated Silvermoon Health Potion","Healthstone","Dampen Harm","Diffuse Magic","Zen Meditation","Touch of Death"}
def go(n,P):
    print(f"\n=== {n} deaths {[(round(t,1),m) for t,m,_ in P.get('deaths',[]) if t<90][:5]}")
    F=C.defaultdict(list)
    for x in P['taken']:
        a=nm(x[2])
        if -15<=x[0]<=65 and a=='Feast of Misery': F[round(x[0]*2)/2].append((x[1][:3],round((x[3]+x[4])/1e3),x[6]))
    for t in sorted(F): print(f"  Feast {t:5} total {sum(v[1] for v in F[t])/1e3:.2f}M  "+" ".join(f"{m}:{v}" for m,v,_ in F[t]))
    D=[(round(x[0],1),x[1][:3],round((x[3]+x[4])/1e3)) for x in P['taken'] if nm(x[2])=='Razor Dive' and -15<=x[0]<=65]
    print("  Dive on healer",[d for d in D if d[1]=='hea'],"\n  Dive by member",dict(C.Counter(d[1] for d in D)))
    b=C.Counter()
    for x in P['taken']:
        if x[1]=='healer' and -10<=x[0]<60: b[nm(x[2]) if x[2] else 'melee '+str(x[5])]+=x[3]+x[4]
    print("  healer took",[(k,round(v/1e6,2)) for k,v in b.most_common(9)])
    cs=[(round(x[0],1),x[1][:3],nm(x[2])) for x in P['casts'] if -15<=x[0]<=65 and nm(x[2]) in CD]
    print("  cds"," ".join(f"{t}:{m}:{a.replace(' ','')}" for t,m,a in cs))
    e=[(round(t,1),y[6:],s) for t,y,ce,cg,s,d in P['enemy'] if ce==245855 and -15<=t<=65]
    print("  spirit",[(t,y,nm(s)) for t,y,s in e][:40])
go('ref',R)
for f in sys.argv[1:]:
    for n,P in pickle.load(open(f,'rb')).items(): go(n,P)
