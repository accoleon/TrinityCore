#!/usr/bin/env python3
"""Dummy stage: the named wing1 roster bots (their gear blocks, default builds) under a fresh suffix, all on one Raider's
Training Dummy (spawn 850249) in Stormwind. Usage: dummy_stage.py ROSTER.stage OLDSUFFIX NEWSUFFIX NAME... > dummy.stage"""
import re, sys
src, old, new, names = sys.argv[1], sys.argv[2], sys.argv[3], sys.argv[4:]
blocks, cur = {}, None
for line in open(src):
    m = re.match(r'bot (\S+)', line)
    if m:
        cur = m.group(1); blocks[cur] = [line.rstrip('\n')]
    elif cur and (line.startswith('  ') or not line.strip()):
        if line.strip(): blocks[cur].append(line.rstrip('\n'))
    else:
        cur = None
print(f"# Dummy windows: {', '.join(names)} from {src.split('/')[-1]} under the suffix {new}, default builds, all on the Raider's Training Dummy spawn 850249.")
print("defaults\n  level 90\n  goal none\n")
for n in names:
    b = blocks[n + old]
    nn = n + new
    print(b[0].replace(n + old, nn, 1))
    for l in b[1:]:
        print(l)
    print("  at 0 -8747 358.6 101.4")
    print(f"  .bots teleport {nn} -8747 358.6 101.4 0")
    print(f"  .bots target {nn} victim spawn 850249\n")
