#!/usr/bin/env python3
"""Writes three.stage beside this file: 86656, 89206 and 83275 on the guide sources that have them."""
import pathlib
Z = r'Leveling Guides\Midnight (80-90)\Full Zones (Story + Side Quests)'
R = r'RestedXP Midnight'
out = ["# Brutal Feast (86656), Break and Enter (89206) and Gear Enchanting (83275), each on the sources that have it.",
       "defaults", "  gear provision dps", "  goal questing", ""]


def bot(name, level, look, lines):
    out.extend([f"bot {name} {look}", f"  level {level}", *("  " + line for line in lines), ""])


P, M = "human male paladin retribution", "human female mage frost"
za, zr = Z + r"\Zul'Aman (Full Zone)", R + r"\cb) Zul'Aman Route 4 (A)"
bot("Feastra", 84, P, ["quests rewarded 86655", "quest 86656 held", "at 0 3463 -8331 800", f'route "{zr}" step 175'])
bot("Feastrb", 84, M, ["quests rewarded 86655", "quest 86656 held 1/3 1/1 0/1 1/1 0/1 1/1 1/1", "at 0 3387 -8331 799.5", f'route "{zr}" step 177'])
bot("Feastza", 84, P, ["quests rewarded 86655", "quest 86656 held", "at 0 3463 -8331 800", f'route "{za}" step 120'])
bot("Feastzb", 84, M, ["quests rewarded 86655", "quest 86656 held 1/3 0/1 1/1 1/1 0/1 1/1 1/1", "at 0 3462 -8400 800", f'route "{za}" step 122'])
e, s = Z + r"\Eversong Woods (Full Zone)", R + r"\a) ASilvermoon & Voidstorm (A)"
Q = "quests rewarded 89200 89201 89205"
bot("Wardra", 82, P, [Q, "quest 89206 held", "at 0 9142 -4855 6.5", f'route "{s}" step 192'])
bot("Wardrb", 82, M, [Q, "quest 89206 held", "at 0 9139 -4864 -6.9", f'route "{s}" step 192'])
bot("Wardza", 82, P, [Q, "quest 89206 held", "at 0 9139 -4864 -6.9", f'route "{e}" step 85'])
bot("Wardzb", 82, M, [Q, "quest 89206 held", "at 0 9139 -4864 -6.9", f'route "{e}" step 85'])
d = R + r"\bv) Isle of Dorn Route (A) 2"
bot("Ringra", 73, P, ["at 2552 2616 -2619 220", f'route "{d}" step 256'])
bot("Ringrb", 73, M, ["quest 83275 held", "at 2552 2616 -2619 220", f'route "{d}" step 257'])
bot("Ringrc", 73, M, ["at 2552 2616 -2619 220", f'route "{d}" step 256'])
pathlib.Path(__file__).with_name("three.stage").write_text("\n".join(out))
