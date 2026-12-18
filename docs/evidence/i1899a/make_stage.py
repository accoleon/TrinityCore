#!/usr/bin/env python3
"""Write a Den of Nalorakk stage for one arm: i1877a/den.stage's party with its healer (Baehelk, Restoration druid)
replaced by a Holy priest (10 parties) and by a Discipline priest (10 parties), each bot name suffixed per party.

usage: make_stage.py <den.stage> <arm letter pair, e.g. a b> > <out.stage>
"""
import re, sys

src, holy_letter, disc_letter = sys.argv[1], sys.argv[2], sys.argv[3]
text = open(src).read()
blocks = re.split(r"\n(?=bot |party )", text)
bots = {b.split()[1]: b.rstrip() for b in blocks if b.startswith("bot ")}
others = ["Vorgufen", "Flodim", "Brachorhou", "Kriadrar"]
out = ["# item 1899 rotation leg: i1877a/den.stage with the healer replaced by a Holy or a Discipline priest",
       "include library/the-venomous-abyss/lfr/priest-holy.p50.stage",
       "include library/the-venomous-abyss/lfr/priest-discipline.p50.stage", "",
       "defaults", "  goal none", ""]
for letter, healer, race, spec, tmpl in ((holy_letter, "Lumeth", "Troll", "Holy", "priest_holy_p50"),
                                         (disc_letter, "Penitra", "Undead", "Discipline", "priest_discipline_p50")):
    for i in range(10):
        suf = letter + "abcdefghij"[i]
        names = {n: n + suf for n in others}
        for n in others:
            out.append(bots[n].replace(f"bot {n} ", f"bot {names[n]} ", 1))
            out.append("")
        h = healer + suf
        out += [f"bot {h} {race} Female Priest {spec} 90 from {tmpl}", ""]
        out += [f"party {names['Vorgufen']},{h},{names['Flodim']},{names['Brachorhou']},{names['Kriadrar']}", "  finder 3051", ""]
print("\n".join(out))
