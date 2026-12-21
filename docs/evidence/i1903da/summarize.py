#!/usr/bin/env python3
"""The report rows of a set's mplus-compare outputs: per ability the casts per minute (census, stand +0..+15 and +0..+30)
and the party damage per in-combat second (audit). Usage: summarize.py DIR [DIR...]"""
import re, sys
WANT = [("Druid-Feral", "Ferocious Bite"), ("Druid-Feral", "Primal Wrath"), ("Druid-Feral", "Ravage"), ("Druid-Feral", "Swipe"), ("Druid-Feral", "Rake"),
        ("Rogue-Outlaw", "Between the Eyes"), ("Rogue-Outlaw", "Blade Flurry"), ("Rogue-Outlaw", "Dispatch"),
        ("Warrior-Arms", "Execute"), ("Warrior-Arms", "Overpower"), ("Warrior-Arms", "Cleave"),
        ("Shaman-Restoration", "Chain Heal"), ("Shaman-Restoration", "Healing Wave"), ("Shaman-Restoration", "Chain Lightning"),
        ("Monk-Brewmaster", "Keg Smash"), ("Monk-Brewmaster", "Breath of Fire")]
def census(path):
    out, spec = {}, None
    for line in open(path):
        m = re.match(r"-- (\S+): casts per minute", line)
        if m:
            spec = m.group(1); continue
        m = re.match(r"(\d+)\s+(.+?)\s{2,}(\S+)\s+(\S+)\s+(\S+)", line)
        if spec and m and (spec, m.group(2).strip()) not in out:
            out[(spec, m.group(2).strip())] = (m.group(3), m.group(4))
    return out
def audit(path):
    for line in open(path):
        if line.startswith("party (sum of /cs)"):
            f = line.split()
            return f[6], f[9], f[10]
        if line.startswith("headline:"):
            head = line.strip()
    return None
dirs = sys.argv[1:]
cs = {d: (census(f"{d}/census-stand15.txt"), census(f"{d}/census-stand30.txt")) for d in dirs}
print("| spec | ability | reference +30 | " + " | ".join(f"{d.rstrip('/').split('/')[-1]} +15 / +30" for d in dirs) + " |")
print("|---|---|---|" + "---|" * len(dirs))
for spec, ab in WANT:
    ref = cs[dirs[0]][1].get((spec, ab), ("-", "-"))[0]
    print(f"| {spec.split('-')[1]} | {ab} | {ref} | " + " | ".join(f"{cs[d][0].get((spec, ab), ('-', '-'))[1]} / {cs[d][1].get((spec, ab), ('-', '-'))[1]}" for d in dirs) + " |")
print()
print("| set | party /cs +15 (ratio) | party /cs +30 (ratio) |")
print("|---|---|---|")
for d in dirs:
    a15, a30 = audit(f"{d}/audit-stand15.txt"), audit(f"{d}/audit-stand30.txt")
    print(f"| {d.rstrip('/').split('/')[-1]} | {a15[1]} ({a15[2]}) | {a30[1]} ({a30[2]}) |  ref {a15[0]} / {a30[0]}")
