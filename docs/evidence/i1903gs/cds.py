"""Bloodlust, damage potion, trinket and major cooldowns against the stand's formation: seconds after the first second with 10 creatures struck, and creatures the party strikes a second in the 10 s after the press."""
from common import *
MAJ={'Avatar','Bladestorm','Colossus Smash','Incarnation: Avatar of Ashamane',"Tiger's Fury",'Frantic Frenzy','Adrenaline Rush','Killing Spree','Invoke Niuzao, the Black Ox','Voracious Heart of Ula\'tek','Liquid Luster','Potion of Recklessness',"Light's Potential",'Heroism','Bloodlust','Blood Fury','Berserking','Primal Rage','Time Warp','Drums'}
LUST={2825,32182,80353,390386,264667,444257}
def rows(s,ref):
    h,big,W=crowd(s); out=[]
    if not W: return out
    if ref: P=[(c[0],s['who'].get(c[1]),c[4]) for c in s['raw']['casts'] if c[2]=='cast' and (c[4] in MAJ or c[3] in LUST)]
    else:
        P=[]
        for t,g,f,x,y,d in s['raw']['rows']:
            n=None
            if f in('rotation.cast_verified','rotation.cast_unverified'): n=name.get(d['spell'],str(d['spell'])); n='Bloodlust' if d['spell'] in LUST else n
            elif f=='trinket.used': n='trinket '+d['name']
            elif f=='consumable.used' and 'potion' in d['category'] and 'heal' not in d['category']: n='potion '+d['name']
            if n and (n in MAJ or n=='Bloodlust' or n.startswith(('trinket','potion'))): P.append((t,s['who'].get(g),n))
    for a,b in W:
        if b-a<15: continue
        seen=set()
        for t,w,n in P:
            if a-12<=t<b and (w,n) not in seen:
                seen.add((w,n)); out.append((round(a),w,n,round(t-a,1),round(st.mean(len(h.get(q,())) for q in range(int(t),int(t)+10)),1)))
    return out
for nm,side,r in(('REF',refs(),1),('OURS',ours(),0)):
    T=C.defaultdict(list)
    for s in side:
        fst=True
        for a,w,n,dt,en in rows(s,r):
            f=crowd(s)[2][0][0]; T['first stand' if a==round(f) else 'later stands',w,n].append((dt,en,s['level']))
    print('==',nm)
    for k,v in sorted(T.items(),key=str):
        if k[1] in(*SPECS,'Restoration') or k[2] in('Bloodlust','Heroism','Time Warp'): print('  ',k,'n',len(v),'after s',[x[0] for x in v][:10],'enemies',round(st.median(x[1] for x in v),1))
