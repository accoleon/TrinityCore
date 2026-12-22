"""ref_stretch.py: the same stretch of the stored +20..+25 references, from the last hit on the last pack before the urns (route pull 12 or
the run's own pack there) to The Hoardmonger's pull (22537757: not stored, the last urn + 13.5 s, the others' mean).
usage: nice -n 19 uv run --with click python ref_stretch.py"""
import sys,collections
sys.argv=[sys.argv[0]]
exec(open("/home/accoleon/wowmidnight/stacks/active/i1903go/tree/docs/evidence/i1903ep/ref_offerings.py").read().split("\nfor rid in sys.argv")[0])
for rid in "22537757 22980036 27700909 27681167 26582959 27596246".split():
    r=mpc.resolve_ref(rid,C); pl=r.players(); own=r.owner()
    rec=r.record; boss=next((x["fight_start_s"] for x in rec["pulls"] if x["boss"]=="The Hoardmonger"),None)
    urns=[(r.fs(e["timestamp"]),e["sourceID"]) for e in r.events("Casts","Friendlies",check=False) if e.get("abilityGameID")==1239490 and e["type"]=="cast"]
    urns=[u for u in urns if not boss or u[0]<boss]; end=boss or max(urns)[0]+13.5
    H={}; by=collections.defaultdict(set)   # creature -> hit times, second -> members that hit or were hit
    for et,side in (("DamageDone","t"),("DamageTaken","s")):
        for e in r.events(et,"Friendlies",0,end+30,check=False):
            t=r.fs(e["timestamp"])
            if side=="t": k=(e.get("targetID"),e.get("targetInstance",0)); m=own.get(e.get("sourceID"),e.get("sourceID"))
            else: k=(e.get("sourceID"),e.get("sourceInstance",0)); m=e.get("targetID")
            if k[0] in pl or m not in pl or k[0] is None or k[0]<=0 or k[0] in own: continue
            H.setdefault(k,[]).append(t); by[int(t)].add(m)
    u0=min(urns)[0]; u1=max(urns)[0]
    before=[max(x for x in v if x<=end) for k,v in H.items() if min(v)<u0-8 and max(v)<end-3 and len(v)>5 and max(v)<u0+20]
    a=max(before); late=[k for k,v in H.items() if a-1<min(v)<end-1 and len(v)>5]
    alive=[k for k in late if max(H[k])>end]; f1=min([min(H[k]) for k in late] or [end])
    c=collections.Counter()
    for s in range(int(a),int(end)):
        n=len(set().union(*(by[x] for x in range(s-1,s+2))))
        c["one member fights (draws)" if n==1 else "two or more fight" if n>1 else "nobody fights"]+=1
    print(f"{rid} +{rec['mythic_level']}: last pack ends {a:.0f}, urns {u0:.0f}-{u1:.0f} by {len({x[1] for x in urns})}, end {end:.0f}: {end-a:.0f} s = {dict(c)}; "
          f"next packs first hit {f1:.0f}, creatures {len(late)}, alive at the boss's pull {len(alive)}; last urn to the pull {end-u1:.1f}")
