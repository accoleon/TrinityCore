"""clones.py: Shadow Clones per attack cast, by side (casts of clone grouped within 250 ms)"""
import sys,collections as C; sys.path.insert(0,'qg'); import lib
S=lib.load('qz.pkl'); G=lib.groups(S)
P=[("Evis+CdG",(196819,441776),1269205),("BlackPowder",(319175,),1269565),("SecretTech",(280719,),1269560),("ShurikenStorm",(197835,),1269340),("Backstab",(53,),1269209),("Shadowstrike",(185438,),1269336)]
for g,ss in G.items():
    o=[]; fin=0; fc=0
    for n,cs,cl in P:
        c=sum(1 for x in ss for t,s in x.s["c"]["Subtlety"] if s in cs); k=0
        for x in ss:
            last=-9
            for t in sorted(d[0] for d in x.s["d"] if d[1]=="Subtlety" and d[2]==cl):
                if t-last>.25: k+=1
                last=t
        o.append(f"{n} {k}/{c}={k/max(1,c):.2f}")
        if n in("Evis+CdG","BlackPowder","SecretTech"): fin+=c; fc+=k
    gen=sum(1 for x in ss for t,s in x.s["c"]["Subtlety"] if s in (197835,53,185438,426591,114014))
    print(g,"; ".join(o),"| finishers",fin//len(ss),"clone share",round(fc/fin,2),"builders",gen//len(ss),"builders per finisher",round(gen/fin,2), "dances",sum(1 for x in ss for t,s in x.s["c"]["Subtlety"] if s==185313)//len(ss))
