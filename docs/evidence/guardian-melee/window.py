import json, sys
src, dst = sys.argv[1], sys.argv[2]
wins = [w.split(",") for w in sys.argv[3:]]
r = json.load(open(src))
out = [x for x in r if any(a <= x["time"] <= b for a, b in wins)]
json.dump(out, open(dst, "w"))
