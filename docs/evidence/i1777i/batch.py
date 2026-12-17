#!/usr/bin/env python3
"""Writes one stage file of five raid finder Nek'zali raids (the default reference stage, each raid's bots renamed with
its own suffix: <batch letter><raid letter a-e>), plus the park file that logs the batch out, and prints the leaders.
Usage: batch.py <reference.stage> <batch letter> <out dir>"""
import re, sys
from pathlib import Path

src, batch, out = Path(sys.argv[1]), sys.argv[2], Path(sys.argv[3])
text = src.read_text()
names = re.findall(r"^bot (\w+)", text, re.M)
parts, park, leaders = [], [f"# parks batch {batch}"], []
for k in "abcde":
    suffix = batch + k
    rename = {n: n[: 12 - len(suffix)] + suffix for n in names}
    body = text
    for old in sorted(names, key=len, reverse=True):
        body = re.sub(rf"\b{old}\b", rename[old], body)
    parts.append(f"# raid {suffix}\n" + body)
    park += [f".bots logout {rename[n]}" for n in names]
    leaders.append(rename[names[0]])
(out / f"nekzali-batch-{batch}.stage").write_text("\n".join(parts))
(out / f"park-{batch}.stage").write_text("\n".join(park) + "\n")
print(" ".join(leaders))
