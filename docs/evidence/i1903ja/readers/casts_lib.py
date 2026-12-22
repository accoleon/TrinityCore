"""Names, instant casts and fight spans shared by the readers of this set."""
import collections as C, json, statistics as st, sys
NAME = {241808: 'Territorial Matriarch', 241809: 'Curious Yearling', 241813: 'Thornclaw Gatherer', 241814: 'Earthwhisper Tender', 241816: 'Keen-Eyed Striker', 245752: 'Keen-Eyed Striker (perch)', 241869: 'Avatar of Determination', 241872: 'Frigid Mauler', 241874: 'Frostfang', 241876: 'Glacial Revenant',
        241911: 'Terra Rumbler', 245139: 'Stormbound Mystic', 245143: 'Ruthless Totemcaller', 245145: 'Bonded Beasttamer', 245146: 'Grizzled Warbringer', 245148: 'Grizzled Warbringer (rider)', 245190: 'Loyal Saberfang', 245567: 'Starvation Effigy', 245855: 'Spirit of Hunger', 248666: 'Magma Totem', 272074: 'Volatile Totem'}
SP = {1241214: 'Earth Bolt', 1297696: 'Healing Breeze', 1238440: 'Razor Dive', 1240280: 'Pulverize', 1241463: 'Glacial Tomb', 1309919: 'Frigid Roar', 1239860: 'Cryo Surge', 1296518: 'Rumbling Ward', 1246687: 'Lightning Bolt', 1297778: 'Arc Lightning', 1246820: 'Magma Totem',
      1246847: 'Shoot', 1246860: 'Bestial Wrath', 1266207: 'Reposition', 1246957: 'Primal Echo', 1246986: 'Poison Spear Volley', 1238801: 'Insatiable Hunger', 1238687: 'Feast of Misery', 1238760: 'Starvation Effigy', 1297699: 'Rotten Supplies', 1239394: 'Scavenge', 1241226: 'Bloodrush', 1238053: "Mother's Wrath", 1241217: 'Shredding Claws'}
# instant casts have no row of ours: both sides from the hits (spell of the hit -> the cast), a new cast after GAP s without one
INST = {1238439: (1238440, 8), 1297699: (1297699, 5), 1239871: (1239860, 10), 1296519: (1296518, 12)}
def q(v, p): v = sorted(v); return v[int(round(p * (len(v) - 1)))]
def show(v): return f'{q(v,.5):6.2f} ({q(v,.1):.1f}-{q(v,.9):.1f}) n{len(v)}' if v else '-'
def life(x):
    """Spans of the unit's fights: every event of it, cut where nothing happens for 25 s."""
    t = sorted([h[0] for h in x['hits']] + [c[0] for c in x['casts']] + [i for i in x['taken'] if i] + [p[0] for p in x['pos']] + [s for d in x.get('dealt', []) for s in d[:2]] + x.get('engaged', []) + [i[0] for i in x['ints']])
    if not t: return []
    s = [[t[0], t[0]]]
    for a in t[1:]:
        if a - s[-1][1] > 25: s.append([a, a])
        s[-1][1] = a
    return s
