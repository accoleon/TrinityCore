"""seq.py: the 8 casts before and after each Goremaw's Bite, with the combo points where ours log them."""
import sys, pickle, collections as C
D = pickle.load(open('nb.pkl','rb')); spec='Rogue-Subtlety'
N={185313:'DANCE',121471:'BLADES',280719:'TECH',426591:'BITE',1856:'Van',196819:'Evis',319175:'BP',197835:'SS',185438:'SStr',53:'BS',315496:'SnD',441776:'CdG',114014:'Toss',1966:'feint',36554:'step',1297761:'TRINKET'}
def show(p, n, off=0):
    c=[]
    for t,s in sorted(p['c']):
        if s in N and not (c and c[-1][1]==s and t-c[-1][0]<.35): c.append((t,s))
    k=0
    for i,(t,s) in enumerate(c):
        if s==426591:
            k+=1
            if k<=off: continue
            print(f"{t:7.1f} "+' '.join(f"{N[x]}{y-t:+.1f}" for y,x in c[max(0,i-7):i+8])); 
            if k>=off+n: break
show(D['ref']['26968381'][spec],14)
for k in ((3,'ab'),(3,'bc')): print(k); show(D['ours'][k][spec],16)
