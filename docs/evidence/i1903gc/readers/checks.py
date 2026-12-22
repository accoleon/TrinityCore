"""Console checks of the staged bots; prints the measured values beside the expected ones. Usage: checks.py [name ...]"""
import sys
import time

from con import cast, con
from hits import last_id, rows


def until_cast(bot, spell, target='self', tries=60, hp=60):
    for _ in range(tries):
        got = cast(bot, spell, target, hp)
        if got[0] not in (126,):
            return got
        time.sleep(.1)
    return got


def fire_breath():
    con('bots dummies Tenqb 2 225982 3 45')
    time.sleep(2)
    first = last_id()
    time.sleep(32)
    got = [(t, p) for t, f, p in rows('Tenqb', first, 'damage') if p['spell'] == 357209 and not p['crit']]
    tick = None
    for t, p in got:
        if p['kind'] == 'periodic':
            tick = p['amount']
        elif p['kind'] != 'periodic' and tick:
            print(f'Fire Breath: first hit {p["amount"]}, tick {tick}, ratio {p["amount"] / tick:.2f}')
    tel = [r for r in rows('Tenqb', first, 'damage') if r[2]['spell'] == 357209 and r[2]['kind'] != 'periodic']
    print('  hits', [(p['amount'], p['crit']) for t, f, p in tel], 'ticks', [p['amount'] for t, p in got if p['kind'] == 'periodic'][:30:6])


def ray_of_frost():
    con('bots dummies Tenqg 1 225982 3 30')
    time.sleep(1)
    first = last_id()
    print('Ray of Frost cast', until_cast('Tenqg', 205021, 'creature:225982'))
    time.sleep(6)
    got = [(t, p) for t, f, p in rows('Tenqg', first, 'damage') if p['spell'] == 205021]
    print('  ticks', [(t - got[0][0], p['amount'], p['crit']) for t, p in got])


def shadowburn():
    print(con('bots enemycast Tenqf 241874 0 5')[:200])
    time.sleep(1.5)
    first = last_id()
    print(con('bots enemyhp Tenqf 241874 0.3'))
    print('Shadowburn cast', until_cast('Tenqf', 17877, 'creature:241874'))
    time.sleep(1)
    print('  rows', [(p['spell'], p['amount'], p['killed']) for t, f, p in rows('Tenqf', first, 'damage') if p['spell'] == 17877 or p['killed']])


def vampiric_embrace():
    con('bots dummies Tenqd 3 225982 3 40')
    time.sleep(3)
    first = last_id()
    print('Vampiric Embrace cast', until_cast('Tenqd', 15286))
    time.sleep(13)
    area = {373279, 199486, 1227621, 394979, 1310088, 1286970, 1325140, 1310209, 0}
    got = rows('Tenqd', first)
    heals = [(t, p) for t, f, p in got if f == 'heal' and p['spell'] == 15290]
    if not heals:
        return print('  no heal')
    lo, hi = heals[0][0] - 500, heals[-1][0]
    damage = sum(p['amount'] for t, f, p in got if f == 'damage' and lo < t <= hi and p['spell'] not in area)
    healed = sum(p['amount'] for t, p in heals)
    print(f'  {len(heals)} heals on {sorted({p["target"] for t, p in heals})}, {healed} of {damage} counted damage = {healed / damage:.3f}, expected 0.400')


def cooldown_heals():
    for bot, spell, tick in (('Tenqi', 740, 157982), ('Tenmist', 115310, 115310)):
        first = last_id()
        print(spell, cast(bot, spell))
        time.sleep(5)
        got = [p for t, f, p in rows(bot, first, 'heal') if p['spell'] == tick]
        print('  ', tick, len(got), 'heals, non-crit', sorted({p['amount'] for p in got if not p['crit']})[:4], sorted({p['amount'] for p in got if not p['crit']})[-3:])
        print('  ', con(f'bots dmgmods {bot} {tick}').split('\n')[0][-160:])


if __name__ == '__main__':
    for name in sys.argv[1:] or ('fire_breath', 'ray_of_frost', 'shadowburn', 'vampiric_embrace', 'cooldown_heals'):
        globals()[name]()
