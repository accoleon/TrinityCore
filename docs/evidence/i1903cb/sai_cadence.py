#!/usr/bin/env python3
"""SmartAI cadence on Den of Nalorakk from the slice's `SmartAI diag` lines: per creature (entry, guid counter, party
suffix taken from its victim or target name), its engaged seconds (state lines, one a second), its successful casts per
spell (result 0) per engaged minute and per minute with two or more players on its threat list (a random
player other than the top threat exists), the refusals by result, the no-target fires, and casts per engaged minute and the first-cast time.

Usage: sai_cadence.py SERVER_LOG [ENTRY ...]
"""
import collections, re, statistics, sys

SUFFIXES = ("Viadok", "Kukokarn", "Tuflashor", "Tretrarrei", "Saedraglia", "Tretrarreis", "Saedragliax")
def suffix(name):
    for b in sorted(SUFFIXES, key=len, reverse=True):
        if name.startswith(b):
            return name[len(b):]
    return None

entries = {int(e) for e in sys.argv[2:]}
state = re.compile(r"SmartAI diag state: t (\d+) (\d+) guid (\d+) engaged (\d) .* online (\d+) victim (\S+) casting")
cast = re.compile(r"SmartAI diag cast: t (\d+) (\d+) (.+?) guid (\d+) spell (\d+) event (\d+) (?:result (\d+) -> (\S+)|no target .* victim (\S+))")
eng = collections.defaultdict(list)           # key -> engaged times
two = collections.Counter()                   # key -> state seconds with 2+ players on the threat list
names = {}
ok = collections.defaultdict(list)            # (key, spell) -> times
refused = collections.defaultdict(collections.Counter)
notarget = collections.Counter()
for line in open(sys.argv[1], errors="replace"):
    if "SmartAI diag" not in line:
        continue
    m = state.search(line)
    if m:
        t, entry, guid, e, online, victim = int(m[1]), int(m[2]), int(m[3]), m[4], int(m[5]), m[6]
        s = suffix(victim)
        if s is None or (entries and entry not in entries) or e != "1":
            continue
        eng[(entry, guid, s)].append(t)
        if online >= 2:
            two[(entry, guid, s)] += 1
        continue
    m = cast.search(line)
    if m:
        t, entry, name, guid, spell = int(m[1]), int(m[2]), m[3], int(m[4]), int(m[5])
        if entries and entry not in entries:
            continue
        names[entry] = name
        who = m[8] or m[9]
        s = suffix(who or "")
        if s is None:
            continue
        key = (entry, guid, s)
        if m[7] is None:
            notarget[(key, spell)] += 1
        elif m[7] == "0":
            ok[(key, spell)].append(t)
        else:
            refused[(key, spell)][int(m[7])] += 1

per_spell = collections.defaultdict(lambda: {"units": 0, "casts": 0, "eng_s": 0.0, "two_s": 0, "first": [], "iv": [], "notarget": 0, "refused": collections.Counter()})
spells_of = collections.defaultdict(set)
for (key, spell) in list(ok) + list(refused) + list(notarget):
    spells_of[key[0]].add(spell)
for key, times in eng.items():
    life = (times[-1] - times[0]) / 1000 + 1
    for spell in spells_of[key[0]]:
        p = per_spell[(key[0], spell)]
        casts = sorted(ok.get((key, spell), []))
        p["units"] += 1; p["casts"] += len(casts); p["eng_s"] += life; p["two_s"] += two[key]
        if casts:
            p["first"].append((casts[0] - times[0]) / 1000)
        p["iv"] += [(b - a) / 1000 for a, b in zip(casts, casts[1:])]
        p["notarget"] += notarget.get((key, spell), 0)
        p["refused"].update(refused.get((key, spell), {}))
print("entry name | spell | units | engaged s | casts | casts/engaged min | s with 2+ on threat | casts per such min | first cast median s | interval median s (n) | no-target fires | refusals by result")
for (entry, spell), p in sorted(per_spell.items()):
    print(f"{entry} {names.get(entry, '?')} | {spell} | {p['units']} | {p['eng_s']:.0f} | {p['casts']} | {60 * p['casts'] / max(1, p['eng_s']):.2f} | {p['two_s']} | {60 * p['casts'] / max(1, p['two_s']):.2f}"
          f" | {statistics.median(p['first']) if p['first'] else 0:.1f} | {statistics.median(p['iv']) if p['iv'] else 0:.1f} ({len(p['iv'])})"
          f" | {p['notarget']} | {dict(p['refused'].most_common(5))}")
