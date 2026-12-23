exec(open("bb.py").read().split('print("BB casts"')[0])
h=[(f(e),e["type"],e.get("stack")) for e in r.events("Buffs") if e.get("targetID")==t and e["abilityGameID"]==273947 and e["type"]!="removebuff"]
import bisect
near=lambda x,L:min(abs(x-y) for y in L)
ec=[x for x in g if near(x[0],bb)>.3]; ca=[x for x in g if near(x[0],bb)<=.3]
for n,q in (("cast",ca),("echo",ec)): print(n,len(q),"with a Hemostasis gain within 0.1 s",sum(near(x[0],[y[0] for y in h])<.1 for x in q))
bp=[f(e) for e in r.events("Buffs","Enemies") if e.get("sourceID")==t and e["abilityGameID"]==55078] if 0 else []
