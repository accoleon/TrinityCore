"""bound.py: every draw the 45 s bound ended, under a bound counted from the first contact: the seconds left, and the legs the puller would still reach at its recorded pace a leg."""
import pickle
L=0;T=0;D=0;KS="aa ab ac ad ba bb bc bd".split()
for K in KS:
    ev=pickle.load(open(f"work/{K}.pkl","rb"))["ev"]; b=c=None; rows=[]
    for t,m,f,x,y,p in ev:
        if f=="pull.chain":
            if p["result"]=="begin": b=t; c=None
            elif p["result"]=="stop" and p["why"]=="timeout" and b: rows.append((b,c,t,p["leg"],p["legs"],p["tank_hp_pct"])); 
        elif f=="pull.stand_pack" and b and c is None and p["fighting"]>0: c=t
    for b,c,t,l,n,hp in rows:
        if c is None or c-b<.6: print(K,round(b),"no contact, or a fight already ran at the start: the walk's bound or the old one",f"leg {l}/{n}"); continue
        left=45-(t-c); pace=(t-c)/max(1,l); more=min(n-l,int(left/pace)) if pace else n-l
        print(K,round(b),f"contact +{c-b:.0f} s, stopped {t-c:.0f} s after it at leg {l}/{n}, tank health {hp:.0f} %; {left:.0f} s more: {more} of the {n-l} legs left at {pace:.0f} s a leg"); L+=more; T+=n-l
print("legs more",L,"of",T)
