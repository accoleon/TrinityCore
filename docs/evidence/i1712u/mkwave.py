#!/usr/bin/env python3
"""Compose one wave stage file from reference stage files, each copy with its own two-letter name suffix.

Usage: mkwave.py OUT PARK_OUT STAGE:SUFFIX [STAGE:SUFFIX ...]
Each name is cut to 10 characters before the suffix, so every copy's names are unique and at most 12 long
(`./stack.sh stage --suffix` cuts after appending, which collides). PARK_OUT gets one `.bots logout` per bot.
"""
import re
import sys

out, park, *specs = sys.argv[1:]
parts, names_all = [], []
for spec in specs:
    path, suf = spec.rsplit(':', 1)
    text = open(path).read()
    names = re.findall(r'^bot (\S+) ', text, re.M)
    mapping = {n: n[:10] + suf for n in names}
    def sub_bot(m):
        return f"bot {mapping[m.group(1)]} "
    text = re.sub(r'^bot (\S+) ', sub_bot, text, flags=re.M)
    def sub_group(m):
        return m.group(1) + ','.join(mapping.get(n, n) for n in m.group(2).split(','))
    text = re.sub(r'^((?:raid|party|group) )(\S+)', sub_group, text, flags=re.M)
    text = re.sub(r'(\.bots \w+ )(\S+)', lambda m: m.group(1) + mapping.get(m.group(2), m.group(2)), text)
    parts.append(text)
    names_all += mapping.values()
assert len(names_all) == len(set(names_all)), 'duplicate names'
open(out, 'w').write('\n'.join(parts))
open(park, 'w').write(''.join(f'.bots logout {n}\n' for n in names_all))
print(len(names_all), 'bots')
