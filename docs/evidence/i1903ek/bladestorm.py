"""Spells of the Arms Warrior that hit during a Bladestorm (between two Bladestorm hits up to 1.3 s apart), a minute of it."""
import sys,collections,bisect
import boss
boss.SP=boss.mc.Spells(db2=True)
def ana(sets):
    C=collections.Counter();D=collections.Counter();S=Z=0
    for d in sets:
        b=sorted({y[0] for y in d if boss.SP.name(y[1])=='Bladestorm'})
        S+=sum(q-p for p,q in zip(b,b[1:]) if q-p<1.3); al=max(y[0] for y in d) if d else 0; Z+=al
        for y in d:
            k=bisect.bisect(b,y[0]); n=boss.SP.name(y[1])
            ins=0<k<len(b) and b[k]-b[k-1]<1.3 and y[0]>b[k-1]+.02
            (C if ins else D)[n]+=1
    return C,D,S,Z-S
R=[]
for b in("hoard","sentinel","nalorakk"):
    ref,T,pl,ab=boss.load_ref("26582959",b); boss.SP.names.update(ab); R.append(pl['Warrior-Arms']['dmg'])
O=[x[2] for x in boss.ours("hoard",24,['/home/accoleon/wowmidnight-runtime/evidence/i1903dj/bots-events-final-w5.sqlite.zst:8,9']) if x[0]=='Warrior-Arms']
r,o=ana(R),ana(O)
print(f"seconds in Bladestorm: reference {r[2]:.0f}, ours {o[2]:.0f}\n{'spell':28s} ref in/min out/min | ours in/min out/min")
for k in sorted(set(r[0])|set(r[1])|set(o[0])|set(o[1]),key=lambda k:-(r[0][k])):
    if r[0][k]+r[1][k]+o[1][k]<12: continue
    print(f"{k[:28]:28s} {60*r[0][k]/r[2]:7.1f} {60*r[1][k]/r[3]:7.1f} | {60*o[0][k]/o[2]:7.1f} {60*o[1][k]/o[3]:7.1f}")
