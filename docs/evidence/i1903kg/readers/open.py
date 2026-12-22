"""open.py REF.pkl PKL..: second of the first cast of each cooldown, potion and trinket in -30..31 s: reference | median and spread of the parties"""
from common import *
K={2825:'Bloodlust',32182:'Heroism',107574:'Avatar',227847:'Bladestorm',446035:'Bladestorm',167105:'Colossus Smash',262161:'Warbreaker',13750:'Adrenaline Rush',51690:'Killing Spree',381989:'Keep It Rolling',14185:'Preparation',106951:'Berserk',102543:'Incarnation',5217:"Tiger's Fury",274837:'Feral Frenzy',1243807:'Frantic Frenzy',391528:'Convoke',1295132:'Potion',132578:'Niuzao',325153:'Exploding Keg',123904:'Xuen',387184:'Weapons of Order'}
def go(P):
    D={}
    for c in sorted(P['casts'],key=lambda c:c[0]):
        if -30<c[0]<31 and c[2] in K: D.setdefault((c[1],K[c[2]]),[]).append(round(c[0],1))
    return D
r=go(pickle.load(open(sys.argv[1],'rb'))); W=[[go(P) for P in pickle.load(open(f,'rb')).values()] for f in sys.argv[2:]]
for k in sorted(set(r)|{k for w in W for d in w for k in d}):
    print(k,'ref',r.get(k),*[f"| {f}: {sum(k in d for d in w)} of {len(w)}, first {med([d[k][0] for d in w if k in d])}" for f,w in zip(sys.argv[2:],W)])
