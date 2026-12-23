"""Spoiled Supplies casts: hits on players, throws that came back on the boss (reflected), and Spell Reflection 23920 before the missing one."""
from logs import *
n8=[0,0]
for r,k,f in runs({22980036,24884139,26135323,26968381,26582959,27596246,27700909}):
    ac,_=f.master(); pl=f.players()
    for p in pulls(f,"The Hoardmonger"):
        lo,hi=p["fight_start_s"],p["fight_end_s"]; out=[]
        casts=[f.fs(e["timestamp"]) for e in f.events("Casts","Enemies",lo,hi) if e["abilityGameID"]==1234233]
        H=[f.fs(e["timestamp"]) for e in f.events("DamageTaken","Friendlies",lo,hi) if e["abilityGameID"]==1234734]
        R=[f.fs(e["timestamp"]) for e in f.events("DamageTaken","Enemies",lo,hi) if e["abilityGameID"]==1234734]
        S=[f.fs(e["timestamp"]) for e in f.events("Casts","Friendlies",lo,hi) if e["abilityGameID"]==23920]
        for c in casts:
            if hi-c<8: continue
            w=lambda X,a=0.0,b=8:[round(t-c,1) for t in X if a<=t-c<=b]
            out.append(f"{len(w(H))} hits, back {w(R)}, reflection {w(S,-3)}")
        print(r,k,out)
