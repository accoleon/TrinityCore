#!/usr/bin/env python3
"""Writes the wave's stage file from the fourteen `blood` parties of an earlier set: seven before Loa Speaker Nanea with the tank's Raise Ally on
cooldown (suffixes oa to og), seven at the second gather with the first one's pulls dead and its gate spawns used (pa to pg).
usage: make_stage.py SET.STAGE OUT.STAGE [PARTY]   (PARTY: that suffix alone, renamed to end in z)"""
import re, sys

text = open(sys.argv[1]).read()
blocks = re.split(r"(?=^bot Morvik)", text, flags=re.M)[1:]
out = ["# Parties of `blood` at +21: oa to og before Loa Speaker Nanea, pa to pg at the gather after the first.\n\n"]
for block in blocks:
    old = re.search(r"^bot Morvik(\w\w) ", block, re.M)[1]
    new = {"f": "o", "e": "p"}[old[0]] + old[1]
    if len(sys.argv) > 3 and new != sys.argv[3]:
        continue
    if len(sys.argv) > 3:
        new = new[0] + "z"
    for name in re.findall(r"^bot (\w+)", block, re.M):
        block = re.sub(r"\b%s\b" % name, name[:-2] + new, block)
    block = block.rstrip() + "\n"
    if new[0] == "p":
        block += "  pulls_done 5\n  used 11000478 11000453 11000479\n"
    out.append(block + "\n")
open(sys.argv[2], "w").write("".join(out))
