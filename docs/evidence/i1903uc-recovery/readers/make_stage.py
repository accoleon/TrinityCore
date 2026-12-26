#!/usr/bin/env python3
"""Writes the wave's stage file from the `blood` parties of an earlier set: seven from the entrance (suffixes ea to eg) and seven before
Loa Speaker Nanea (fa to fg), where the tank's Raise Ally is on cooldown, so one raise is left.
usage: make_stage.py SET.STAGE OUT.STAGE"""
import re, sys

text = open(sys.argv[1]).read()
start = text.index("bot Morvikba")
body = text[start:]
out = ["# Fourteen parties of `blood` at +21: ea to eg from the entrance, fa to fg before Loa Speaker Nanea.\n\n"]
for letter in "abcdefg":
    first = body.index("bot Morvikb" + letter)
    end = body.index("party ", first)
    tail = body.index("keystone_route blood", end) + len("keystone_route blood")
    block = body[first:tail].rstrip() + "\n"
    names = [n for n in re.findall(r"^bot (\w+)", block, re.M)]
    for kind in "ef":
        copy = block
        for name in names:
            copy = re.sub(r"\b%s\b" % name, name[:-2] + kind + letter, copy)
        if kind == "f":
            copy += "  cleared 3207,3208\n  pulls_done 32\n  cooldown Morvikf%s 61999 600\n" % letter
        out.append(copy + "\n")
open(sys.argv[2], "w").write("".join(out))
