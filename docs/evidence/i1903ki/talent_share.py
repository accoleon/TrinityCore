"""How many ranked Brewmasters hold each talent of the guide: every ranking page read, dungeons and the raid.  usage: talent_share.py OUT.json"""
import json, sys, collections as C
sys.path.insert(0, '/home/accoleon/wowmidnight/tools/lib'); sys.path.insert(0, '/home/accoleon/wowmidnight/tools')
import wcl
from pycommon import add_wowdb2
add_wowdb2()
from wowdb2 import open_table
DBC = '/home/accoleon/wowmidnight/data/dbc/enUS'
E, DEF, N = open_table('TraitNodeEntry', directory=DBC).by_id, open_table('TraitDefinition', directory=DBC).by_id, open_table('SpellName', directory=DBC).by_id
sp = lambda i: DEF[E[i].get('TraitDefinitionID')].get('SpellID') if i in E and E[i].get('TraitDefinitionID') in DEF else None
w = wcl.GuardedWcl('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs', reserve=250)
who = {}; T = {}
for kind, encs in (('dungeon', (12993, 12825, 61762, 12813, 112521, 61877, 12859, 12923)), ('raid', (3470, 3445, 3455, 3420, 3421, 3492))):
    seen = {}
    for enc in encs:
        for page in (1, 3) if kind == 'dungeon' else (1, 2):
            try: r = w.query('{ worldData { encounter(id: %d) { characterRankings(metric: dps, includeCombatantInfo: true, className: "Monk", specName: "Brewmaster", page: %d) } } }' % (enc, page))["worldData"]["encounter"]["characterRankings"].get("rankings") or []
            except wcl.WclError as e: print(enc, page, str(e)[:120]); continue
            for x in r:
                t = {sp(int(y['talentID'])): y.get('points', 1) for y in x.get('talents') or [] if y.get('talentID')}
                if t: seen[x['name'], (x.get('server') or {}).get('name')] = (x['report']['code'], x['report']['fightID'], enc, [k for k in t if k])
    who[kind] = seen; T[kind] = C.Counter(k for v in seen.values() for k in v[3])
want = [int(a) for a in '1241097 1262628 1262659 387625 393357 280515 455068 325153 1262329 1262017 386965 383994 383698 383697 1263353 322740 116847 196730 450615 1262612 1272821 450989 450990 450508 1241059 322507 123986 450391 322322 387638 387230 322960 388814 388813 196736 322113'.split()]
n = {k: len(v) for k, v in who.items()}; print('players', n)
for s in sorted(want, key=lambda s: -sum(T[k][s] for k in T)): print(s, N[s].get('Name_lang') if s in N else '?', {k: '%d (%.0f%%)' % (T[k][s], 100 * T[k][s] / max(1, n[k])) for k in T})
json.dump({k: list(v.values()) for k, v in who.items()}, open(sys.argv[1], 'w'))
print(w.points_line() if hasattr(w, 'points_line') else '')
