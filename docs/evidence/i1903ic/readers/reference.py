"""reference.py RUN...: for each stored retail run, the bellows of The Hoardmonger and which raid cooldown, own defensive and party absorb each had, with the members' health before it when the log has it."""
import sys, collections as C
sys.path.insert(0, '/home/accoleon/wowmidnight/tools/lib')
import importlib.machinery, importlib.util
from pathlib import Path
ROOT = Path('/home/accoleon/wowmidnight')
l = importlib.machinery.SourceFileLoader('mpc', str(ROOT / 'tools/mplus-compare/mplus-compare')); s = importlib.util.spec_from_loader('mpc', l); mpc = importlib.util.module_from_spec(s); l.exec_module(mpc)
cache = mpc.WclCache(mpc.runtime_root() / 'cache' / 'warcraftlogs'); SP = mpc.Spells()
RAID = {'Healing Tide Totem', 'Spirit Link Totem', 'Rallying Cry', 'Ascendance', 'Ancestral Guidance', 'Tranquility', 'Aura Mastery', 'Darkness', 'Anti-Magic Zone', 'Revival', 'Restoral', 'Power Word: Barrier', 'Divine Hymn', 'Rewind', 'Dream Flight', 'Zephyr', 'Luminous Barrier', 'Evangelism', 'Avenging Wrath', "Convoke the Spirits", 'Invoke Chi-Ji, the Red Crane', "Invoke Yu'lon, the Jade Serpent", 'Life Cocoon', 'Ironbark', 'Pain Suppression', 'Guardian Spirit', 'Blessing of Sacrifice', 'Time Dilation', 'Emerald Communion', 'Vampiric Embrace', 'Apotheosis', 'Flourish', 'Incarnation: Tree of Life', 'Soulcoil Barrier', 'Stasis', 'Divine Toll', 'Holy Prism'}
OWN = {'Astral Shift', 'Die by the Sword', 'Feint', 'Evasion', 'Cloak of Shadows', 'Barkskin', 'Survival Instincts', 'Bear Form', 'Frenzied Regeneration', 'Fortifying Brew', 'Defensive Stance', 'Ice Block', 'Mirror Image', 'Greater Invisibility', 'Blur', 'Netherwalk', 'Exhilaration', 'Aspect of the Turtle', 'Survival of the Fittest', 'Fade', 'Desperate Prayer', 'Dispersion', 'Unending Resolve', 'Dark Pact', 'Icebound Fortitude', 'Anti-Magic Shell', 'Obsidian Scales', 'Renewing Blaze', 'Divine Shield', 'Divine Protection', 'Shield of Vengeance', 'Ardent Defender', 'Guardian of Ancient Kings', 'Diffuse Magic', 'Touch of Karma', 'Dampen Harm', 'Alter Time', 'Healthstone', 'Stone Bulwark Totem', 'Earth Elemental'}
for rid in sys.argv[1:]:
    try: r = mpc.resolve_ref(rid, cache); pl = r.players()
    except Exception as e: print('##', rid, 'ERR', e); continue
    boss = [x for x in (r.record or {}).get('pulls', []) if x.get('boss') == 'The Hoardmonger']
    if not boss: print('##', rid, 'no boss pull'); continue
    B, E = boss[0]['fight_start_s'], boss[0].get('fight_end_s', boss[0]['fight_start_s'] + 400)
    try: taken = [e for e in r.events('DamageTaken', 'Friendlies', B, E, check=False)]
    except Exception as e: taken = []; print('no damage taken', e)
    hit = {}
    for e in taken:
        if e.get('abilityGameID') in (1234681, 1235125) and not e.get('tick') and e.get('targetID') in pl:
            t = r.fs(e['timestamp']) - B; k = next((k for k in hit if abs(k - t) < 8), None)
            if k is None: hit[k := t] = {}
            hit[k].setdefault(e['targetID'], e)
    casts = [(r.fs(e['timestamp']) - B, e['sourceID'], SP.name(e['abilityGameID'])) for e in r.events('Casts', 'Friendlies', B - 200, E, check=False) if e['type'] == 'cast' and e.get('sourceID') in pl]
    if not hit:   # the boss's casts stand in when the log's damage taken is not stored
        try:
            for e in r.events('Casts', 'Enemies', B, E, check=False):
                if e.get('abilityGameID') in (1234681, 1235125) and e['type'] == 'cast': hit.setdefault(r.fs(e['timestamp']) - B, {})
        except Exception as e: print('no enemy casts', e)
    print('##', rid, '+%s' % (r.record or {}).get('mythic_level'), 'pull', round(E - B), 's', [v.get('spec') for v in pl.values()])
    print('   raid cooldowns', [(round(t), n, pl[s].get('spec')) for t, s, n in casts if n in RAID])
    for t, m in sorted(hit.items()):
        near = [n + ('' if n in RAID else f" ({pl[s].get('spec')})") + f' {x - t:+.0f}' for x, s, n in casts if (n in RAID and -11 < x - t < 6) or (n in OWN and -8 < x - t < 3)]
        hp = [f"{pl[k].get('spec')} raw {e.get('unmitigatedAmount', 0) / 1e3:.0f} took {e.get('amount', 0) / 1e3:.0f} absorbed {e.get('absorbed', 0) / 1e3:.0f}" for k, e in m.items()]
        print(f'   bellow {round((t - 8) / 40.1) + 1} at {t:5.0f}:', ', '.join(near)); print('       ', '; '.join(hp))
