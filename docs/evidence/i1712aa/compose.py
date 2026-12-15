#!/usr/bin/env python3
"""Compose one stage file of several raids from stored reference .stage files: each copy's bots renamed with its suffix
(every occurrence, `.bots give` lines included), and with --potions each bot given the damage potion its reference player
drank (the reference .json's cast_counts of Potion of Recklessness 1236994 / Light's Potential 1236616), as many as it drank.

usage: compose.py OUT [--potions] STEM:SUFFIX ...   (STEM = docs/reference/wcl/<stem>, without .stage/.json)"""
import json, re, sys
from pathlib import Path

# spell -> the potion item whose DB2 ItemEffect carries the spell (241288 and 241308, the other quality, have no ItemEffect row)
POTION_ITEM = {1236994: 241289, 1236616: 241309}
ROOT = Path("/home/accoleon/wowmidnight")


def rename(name, suf, used):
    base = name[:12 - len(suf)]
    new = base + suf
    if re.search(r"(.)\1\1", new.lower()) or new in used:
        raise SystemExit("bad name %s" % new)
    used.add(new)
    return new


def main():
    out, args = sys.argv[1], sys.argv[2:]
    potions = "--potions" in args
    args = [a for a in args if a != "--potions"]
    used, parts = set(), []
    for a in args:
        stem, suf = a.split(":")
        text = (ROOT / (stem + ".stage")).read_text()
        ref = json.loads((ROOT / (stem + ".json")).read_text())
        drank = {p["name"]: {int(k): v["n"] for k, v in p["cast_counts"].items() if int(k) in POTION_ITEM} for p in ref["players"]}
        names = re.findall(r"^bot (\S+) ", text, re.M)
        mapping = {n: rename(n, suf, used) for n in names}
        lines, label, cur = [], None, None
        for line in text.splitlines():
            m = re.match(r"# reference-player: (.+)$", line)
            if m:
                label = m.group(1).strip()
            m = re.match(r"bot (\S+) ", line)
            if m:
                cur = m.group(1)
            if line.strip() == "" and cur and label is not None:
                if potions:
                    for spell, n in drank.get(label, {}).items():
                        lines.append("  .bots give %s %d %d  # reference drank %d of spell %d" % (cur, POTION_ITEM[spell], n, n, spell))
                cur, label = None, None
            lines.append(line)
        body = "\n".join(lines) + "\n"
        for old, new in mapping.items():
            body = re.sub(r"\b%s\b" % re.escape(old), new, body)
        parts.append("# ---- copy %s of %s.stage%s\n" % (suf, stem, " (+ reference damage potions)" if potions else "") + body)
    Path(out).write_text("\n".join(parts))


main()
