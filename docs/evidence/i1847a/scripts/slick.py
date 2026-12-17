import json, sys, collections
d = json.load(open(sys.argv[1]))
for f in d:
    sl = [e for e in f["damage"] if e["ability"] in (1309471, 1308556)]
    per = collections.Counter()
    for e in sl: per[e["target"]] += e["amount"] + e["absorbed"]
    tot = sum(per.values())
    print(f"{f['code']}#{f['fight']}: slick/submerge hits {len(sl)} total {tot} per player(size) {tot/f['size']:.0f} victims {len(per)} first {min([e['t'] for e in sl], default=None)} max/player {max(per.values(), default=0)}")
    for e in sl[:40]:
        print("   ", e["t"], e["spec"], e["target"], e["amount"], e["absorbed"], e["x"], e["y"], e["ability"])
