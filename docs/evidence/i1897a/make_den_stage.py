#!/usr/bin/env python3
"""Write ten concurrent copies of i1877a/den.stage's Den of Nalorakk finder party, each bot name suffixed per party.

usage: make_den_stage.py <den.stage> <arm letter> > <out.stage>
"""
import re, sys

src, letter = sys.argv[1], sys.argv[2]
text = open(src).read()
blocks = re.split(r"\n(?=bot |party )", text)
bots = {b.split()[1]: b.rstrip() for b in blocks if b.startswith("bot ")}
party = next(b for b in blocks if b.startswith("party ")).split("\n")[0].split()[1].split(",")
out = ["# item 1897 regression: ten copies of i1877a/den.stage's finder party", "", "defaults", "  goal none", ""]
for i in range(10):
    suf = letter + "abcdefghij"[i]
    for n in party:
        out += [bots[n].replace(f"bot {n} ", f"bot {n}{suf} ", 1), ""]
    out += ["party " + ",".join(n + suf for n in party), "  finder 3051", ""]
print("\n".join(out))
