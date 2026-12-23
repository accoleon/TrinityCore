"""Replays PreyHuntMgr::UpdateOffers for Normal over ten days (every zone holds all thirty targets).

usage: offers.py <first day number> [days]   (day = next daily reset time / 86400)
"""
import sys

first, days = int(sys.argv[1]), int(sys.argv[2]) if len(sys.argv) > 2 else 10
for period in range(first, first + days):
    taken, picks = set(), []
    for zone in (1, 2, 3, 4):
        candidates = [i for i in range(1, 31) if i not in taken]
        pick = candidates[period % len(candidates)]
        taken.add(pick)
        picks.append(f'zone {zone} target {pick} quest {91094 + pick}')
    print(f'day {period}: ' + ', '.join(picks), '| distinct', len(taken))
