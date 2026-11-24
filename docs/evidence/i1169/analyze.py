#!/usr/bin/env python3
"""Item 1169: per-pull, per-healer counts from the DEBUGTEMP1169 and spells.paladin lines of a Server.log window.

usage: analyze.py <window.log> <label>
"""
import collections
import re
import sys

path, label = sys.argv[1], sys.argv[2]
lines = open(path, errors="replace").read().splitlines()
C = collections.defaultdict(collections.Counter)
party = lambda n: n[-1]
gj_first = {}
for i, l in enumerate(lines):
    if m := re.search(r"Greater Judgment: (Qholy\w) Judgment on .*414019 held (\d) shield (\d+)", l):
        C[m[1]]["gj_judgments"] += 1
        C[m[1]]["gj_held"] += m[2] == "1"
    elif m := re.search(r"Greater Judgment: 414019 on .* hit on (Q\w+) spell (\d+) damage (\d+) absorbed (\d+) budget (\d+) -> (\d+)", l):
        h = "Qholy" + party(m[1])
        C[h]["gj_enemy_hits"] += 1
        C[h]["gj_absorbed_hits"] += int(m[4]) > 0
        C[h]["gj_absorbed_total"] += int(m[4])
        C[h]["gj_budget_to_0"] += int(m[6]) == 0
    elif m := re.search(r"Selfless Healer: (\w+) 469435 self heal (\d+) = (\d+)% of spell (\d+) raw heal (\d+) on (\w+)", l):
        C[m[1]]["sh_procs"] += 1
        C[m[1]]["sh_exact"] += int(m[2]) == int(m[5]) * int(m[3]) // 100
    elif m := re.search(r"DEBUGTEMP1169 Holy light heal (\w+) spell (\d+) on (\w+)( \(self\))?: heal (\d+)", l):
        k = "heal_self" if m[4] else "heal_ally"
        C[m[1]][k] += 1
    elif m := re.search(r"DEBUGTEMP1169 Shining Righteousness (\w+) 415091 own Divine Purpose roll chance (\d+) -> (\d)", l):
        C[m[1]]["sotr_casts"] += 1
        C[m[1]]["sotr_roll1"] += m[3] == "1"
    elif m := re.search(r"Shining Righteousness (\w+) 415091 second roll chance (\d+) -> (\d)", l):
        C[m[1]]["sotr_roll2"] += m[3] == "1"
    elif m := re.search(r"Shining Righteousness (\w+) 223819 Divine Purpose activated", l):
        C[m[1]]["dp_activated"] += 1
    elif m := re.search(r"Shining Righteousness (\w+) 415091 first target .*cast 414448", l):
        C[m[1]]["sr_414448"] += 1
    elif m := re.search(r"Beacon of the Savior (\w+) left combat: .* \(still held (\d)\)", l):
        C[m[1]]["bots_removed"] += 1
        C[m[1]]["bots_still_held"] += m[2] == "1"
    elif m := re.search(r"Beacon of the Savior (\w+) transfer 53652", l):
        C[m[1]]["savior_transfer"] += 1
    elif m := re.search(r"Beacon of the Savior (\w+) absorb 1245369", l):
        C[m[1]]["savior_absorb"] += 1
    elif m := re.search(r"Valiance (\w+) consumed 54149: .*\(-(\d+)\)", l):
        C[m[1]]["valiance"] += 1
        C[m[1]]["valiance_3000"] += m[2] == "3000"
    elif m := re.search(r"Solidarity (\w+) buff (\d+): target (\w+) has (\d), shared (\w+) has (\d)", l):
        C[m[1]]["solidarity"] += 1
        C[m[1]]["solidarity_both"] += m[4] == "1" and m[6] == "1"
    elif m := re.search(r"Light's Conviction (\w+) Holy Shock on enemy .*cost (\d+) refund (\d+) .*mana (\d+) -> (\d+)", l):
        C[m[1]]["lc"] += 1
        C[m[1]]["lc_refund_half_cost"] += int(m[3]) * 2 == int(m[2])
    elif m := re.search(r"Divine Guidance (\w+) 460822 stacks", l):
        C[m[1]]["dg_stack_lines"] += 1
    elif m := re.search(r"Divine Guidance (\w+) consumed (\d+) stacks", l):
        C[m[1]]["dg_consumed"] += 1
    elif m := re.search(r"Holy light heal (\w+) spell 19750 on (\w+): heal", l):
        pass
print(f"=== {label}")
for h in sorted(C):
    if h.startswith("Qholy"):
        print(h, dict(sorted(C[h].items())))
