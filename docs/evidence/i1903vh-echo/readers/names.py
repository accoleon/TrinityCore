"""names.py TABLE...: puts the spell names (SpellName) in place of the bare ids of a casts table."""
import re, subprocess, sys, json
W = "/home/accoleon/wowmidnight/dev-tools/wowdb2/bin/wowdb2"; N = {}
def name(m):
    s = m[2]
    if s not in N:
        q = subprocess.run([W, "--json", "get", "SpellName", "--id", s], capture_output=True, text=True).stdout
        f = re.search(r'"Name(?:_lang)?":\s*"([^"]+)"', q); N[s] = f[1] if f else s
    return m[1] + N[s]
for p in sys.argv[1:]:
    t = open(p).read(); open(p, "w").write(re.sub(r"([+-]\d+\.\d )(\d+)(?=[;>])", name, t))
print(len(N), "ids", sum(v.isdigit() for v in N.values()), "without a name")
