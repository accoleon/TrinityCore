#!/usr/bin/env python3
"""gen-stage.py <suffix> <count> [existing names comma list] -> stage file on stdout"""
import sys
suf, n = sys.argv[1], int(sys.argv[2])
exist = sys.argv[3].split(",") if len(sys.argv) > 3 and sys.argv[3] else []
specs = [("human","warrior","arms"),("human","paladin","holy"),("dwarf","hunter","marksmanship"),
 ("human","mage","fire"),("human","priest","shadow"),("dwarf","shaman","elemental"),
 ("human","warlock","destruction"),("human","monk","windwalker"),("nightelf","druid","balance"),
 ("human","deathknight","unholy"),("nightelf","demonhunter","havoc"),("dracthyr alliance","evoker","devastation")]
def nm(i):
    s = ""
    i += 1
    while i: i, r = divmod(i-1, 26); s = chr(97+r) + s
    return s
names = []
out = ["defaults", "  level 90", "  goal none", ""]
for i in range(n):
    name = "Rq" + suf + nm(i)
    r, c, s = specs[i % len(specs)]
    out += [f"bot {name} {r} male {c} {s}", ""]
    names.append(name)
ex = {"Exa":"human warrior arms","Exb":"human paladin holy","Exc":"dwarf hunter marksmanship"}
for e in exist:
    r, c, s = ex[e].rsplit(" ", 2) if False else (ex[e].split()[0], ex[e].split()[1], ex[e].split()[2])
    out += [f"bot {e} {r} male {c} {s}", ""]
    names.append(e)
out.append("raid " + ",".join(names))
print("\n".join(out))
