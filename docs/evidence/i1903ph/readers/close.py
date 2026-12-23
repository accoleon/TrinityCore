"""close.py RUN...: from the tank's stop after a draw of 8 or more (the first of 2 s in a row under 2 yd/s from 3 s before the last first hit on) the seconds until 80 % of the living creatures of the gather stand within 8 yd of it, up to 20 s; ours from the `stand_pack` rows, retail from the creatures' position samples (the nearest within 4 s)."""
import sys
KS=sys.argv[1:]; src=open("tanksec.py").read().split("tot=C.")[0]; sys.argv=["x",*KS]; exec(src)
S=C.defaultdict(list); far=C.defaultdict(C.Counter)
NM={}
for K in KS:
    d=load(K); tk=d["pos"][d["tank"]]; side="ours"; SP={}
    for u in d["units"]: NM[u["entry"]]=u["name"]
    for e in pickle.load(open(W+K+".pkl","rb"))["ev"]:
        if e[2]=="pull.stand_pack": SP.setdefault(int(e[0]),e[5])
    for us in gathers(d):
        a,b=us[0]["start"],us[-1]["start"]
        if len(us)<8 or any(x[0]<=a<=(x[1] or 0) for x in d["boss"].values()): continue
        t0=next((s for s in range(int(b)-3,int(b)+15) if all(math.dist(lin(tk,s+i),lin(tk,s+i+1))<2 for i in(0,1))),None)
        if t0 is None: continue
        r=None; sh=[]
        for s in range(t0,t0+21):
            q=SP.get(s)
            if not q: continue
            un=[x.split(":") for x in q["units"].split(";") if x]
            if len(un)<4: break
            D=[math.hypot(float(x[1])-q["tank_x"],float(x[2])-q["tank_y"]) for x in un]; f=sum(x<=8 for x in D)/len(D); sh.append(f)
            if f>=.8: r=s-t0; break
            for x,y in zip(un,D):
                if y>8 and s-t0>=3: far[side][NM.get(int(x[0]),x[0])+(" still" if x[-1]=="s" else "")]+=1
        S[side].append(r if r is not None else 21); print(K,f"stop {t0} ({b-t0:+.0f} s to the last hit), {len(us)} creatures: 80 % within 8 yd after {r} s; share by second "+" ".join(f"{x:.1f}" for x in sh[:21]))
for k,v in S.items(): v.sort(); print(k,len(v),"stands, median",v[len(v)//2],"s, not in 20 s",sum(x>20 for x in v)); print("   creature-seconds beyond 8 yd from 3 s on:",far[k].most_common(12))
