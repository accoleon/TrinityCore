exec(open("bb.py").read().split('print("BB casts"')[0])
H=C.defaultdict(set)
for e in r.events("DamageDone"):
    if e["sourceID"]==t and e["abilityGameID"]==433895: H[round(f(e),1)].add((e["targetID"],e.get("targetInstance")))
print("log: own Vampiric Strike, distinct enemies",sorted(C.Counter(map(len,H.values())).items()))
