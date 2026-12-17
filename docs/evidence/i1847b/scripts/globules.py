import re, sys, collections
pat = re.compile(r"\[3421 t=([0-9.]+)s i(\d+)\] .*?(rupture: globule .*untouched|casts 1289201 Caustic Globule on \S+ - contact|areatrigger 42396 Caustic Globule #\d+ formed)")
for f in sys.argv[1:]:
    c = collections.defaultdict(lambda: collections.Counter())
    for line in open(f, errors="replace"):
        m = pat.search(line)
        if not m: continue
        t = float(m.group(1)); i = int(m.group(2)); k = m.group(3)
        kind = "untouched" if "untouched" in k else ("contact" if "contact" in k else "formed")
        w = "a<162" if t < 162 else ("b162-200" if t < 200 else "c>=200")
        c[i][kind+":"+w] += 1; c[i][kind] += 1
    print(f.split("/")[-1])
    for i in sorted(c):
        x = c[i]
        print(f"  i{i}: formed {x['formed']} contact {x['contact']} untouched {x['untouched']} (<162 {x['untouched:a<162']}, 162-200 {x['untouched:b162-200']}, >=200 {x['untouched:c>=200']})")
