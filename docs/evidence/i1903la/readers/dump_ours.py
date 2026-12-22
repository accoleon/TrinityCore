"""dump_ours.py DB RUN OUT.pkl [LEVEL]: common.ours once, stored for the other readers."""
import sys,pickle; from common import ours
r=ours(sys.argv[1],int(sys.argv[2]),int(sys.argv[4]) if len(sys.argv)>4 else None); pickle.dump(r,open(sys.argv[3],"wb"))
for x in r: print(x["name"],len(x["units"]),len(x["begins"]),len(x["hits"]),len(x["auras"]),len(x["deaths"]))
