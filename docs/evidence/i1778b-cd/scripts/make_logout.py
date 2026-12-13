#!/usr/bin/env python3
"""Write a stage file that logs out every bot of a stage file (the logout1.stage layout: the bot header, then `.bots logout`).

usage: make_logout.py <in.stage> <out.stage>"""
import re
import sys

with open(sys.argv[2], "w") as f:
    for line in open(sys.argv[1]):
        m = re.match(r"^bot (\S+)(.*)$", line.rstrip("\n"))
        if m:
            f.write(f"bot {m.group(1)}{m.group(2)}\n  .bots logout {m.group(1)}\n\n")
