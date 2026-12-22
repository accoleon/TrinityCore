import sys,statistics as st; sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903ek/tree/docs/evidence/i1903ek')
import boss,phase
boss.SP=boss.mc.Spells(db2=True)
def ana(sets):
    D=[]
    for d,nm in sets:
        r=[(y[0],boss.SP.name(y[1]),y[2]/1e3,bool(y[4])) for y in d if y[5]==nm]
        tk=[(t,a/(2.25 if c else 1)) for t,s,a,c in r if s=='Deep Wounds']
        for t,s,a,c in r:
            if s=='Mortal Strike' and c and any(s2=='Bladestorm' and abs(t2-t)<.25 for t2,s2,_,_ in r):
                b=[x for x in tk if 0<=t-x[0]<=1.05]; f=[x for x in tk if 0<x[0]-t<=1.05]
                if b and f: D.append((b[-1][1],f[0][1]))
                elif f: D.append((0,f[0][1]))
                elif b: D.append((b[-1][1],-1))
    return D
R=[]
for b,nm in phase.NM.items():
    ref,T,pl,ab=boss.load_ref("26582959",b); R.append((pl['Warrior-Arms']['dmg'],nm))
O=[(x[2],"The Hoardmonger") for x in boss.ours("hoard",24,['/home/accoleon/wowmidnight-runtime/evidence/i1903dj/bots-events-final-w5.sqlite.zst:8,9']) if x[0]=='Warrior-Arms']
for n,s in(('ref',ana(R)),('ours',ana(O))): print(n,len(s),[(round(a,1),round(b,1)) for a,b in s][:45])
