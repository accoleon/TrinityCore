"""Which learned value moves the fights after The Hoardmonger, and what they take if gathers were not limited by survival. usage: python3 drivers.py"""
import random, statistics as st
import second_sim as S
rnd = random.Random(1903); med = {k: v[4] * (1e3 if k in ('d1', 'cap') else 1) for k, v in S.DEC.items()}
both = lambda m: (S.play(m, range(16, 22), (4242, -5284), 1, 1, 1, 19)[0], S.play(m, range(23, 28), (4528, -4906), 1, 1, 1, None)[0])
print('all else at its median: seconds of route pulls 16-21 + 23-27 with the value at its lowest and highest decile')
print('  median party', both(med))
for k, v in S.DEC.items():
    r = [both(dict(med, **{k: x * (1e3 if k in ('d1', 'cap') else 1)})) for x in (v[0], v[-1])]; print(f"  {k:4s} {v[0]:>5} {r[0]} sum {sum(r[0]):.0f}   {v[-1]:>5} {r[1]} sum {sum(r[1]):.0f}   width {abs(sum(r[0]) - sum(r[1])):.0f}")
for c in (1.25, 1.5, 2, 3): r = both(dict(med, cap=med['cap'] * c)); print(f'  healing capacity x{c}: {r} sum {sum(r):.0f}')
real = S.project; S.project = lambda *a: True
r = both(med); print('  every gather and overlap accepted (no survival limit):', r, 'sum', round(sum(r)))
r = both(dict(med, d1=med['d1'] * 1.25)); print('  the same with 25% more damage:', r, 'sum', round(sum(r)))
S.project = real
