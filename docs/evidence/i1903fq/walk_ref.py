"""What the references' members cast while nobody fights, and in the first and last seconds round it, from the key's start to its last kill.

usage: uv run --no-project --with 'click>=8.5,<9' python3 walk_ref.py [--all] RUN_ID...

A walk: from the last damage of one fight to the first damage of the next, at least 4 s (after_clock.py's hits: no summons). A cast counts for a walk from 1 s before to
1 s after it. --all lists every spell cast in walks, to find the movement spells; without it only MOVE."""
import collections, os, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '../i1903fl'))
import after_clock as A
MOVE = {2983: 'Sprint', 1850: 'Dash', 252216: 'Tiger Dash', 106898: 'Stampeding Roar', 77761: 'Stampeding Roar', 77764: 'Stampeding Roar', 109132: 'Roll', 115008: 'Chi Torpedo', 119085: 'Chi Torpedo', 6544: 'Heroic Leap', 52174: 'Heroic Leap',
        100: 'Charge', 2645: 'Ghost Wolf', 58875: 'Spirit Walk', 192063: 'Gust of Wind', 114018: 'Shroud of Concealment', 36554: 'Shadowstep', 195457: 'Grappling Hook', 116841: "Tiger's Lust", 192077: 'Wind Rush Totem',
        102401: 'Wild Charge', 16979: 'Wild Charge', 49376: 'Wild Charge', 102417: 'Wild Charge', 48265: "Death's Advance", 190784: 'Divine Steed', 195072: 'Fel Rush', 189110: 'Infernal Strike', 198793: 'Vengeful Retreat',
        783: 'Travel Form', 212552: 'Wraith Walk', 1953: 'Blink', 212653: 'Shimmer', 232893: 'Felblade', 101545: 'Flying Serpent Kick', 444347: "Death Charge", 221883: 'Divine Steed'}
if __name__ == '__main__':
    al = '--all' in sys.argv; ids = [a for a in sys.argv[1:] if a.isdigit()]; m = A.mpc(); tot = collections.Counter(); every = collections.Counter(); walked = 0
    for rid in ids:
        label, hits = A.ref(rid, m); r = m.resolve_ref(rid, m.WclCache(m.runtime_root() / "cache" / "warcraftlogs")); actors, names = r.master()
        ts = [t for t, e, _, a in hits if e not in A.SUMMONS]; gaps = [(0.0, ts[0])] + [(a, b) for a, b in zip(ts, ts[1:]) if b - a >= 4]
        cls = lambda a: actors.get(a, {}).get('subType', '?'); inw = collections.defaultdict(list)
        for e in r.events("Casts", "Friendlies", 0, None, check=False):
            if e.get('type') != 'cast': continue
            t, s = r.fs(e['timestamp']), e.get('abilityGameID')
            g = next((g for g in gaps if g[0] - 1 <= t <= g[1] + 1), None)
            if s in MOVE: every[(cls(e['sourceID']), MOVE[s])] += 1
            if g and (al or s in MOVE): inw[g].append((round(t - g[0], 1), cls(e['sourceID']), MOVE.get(s, s if not isinstance(names, dict) else f"{s} {names.get(s, '')}"))); tot[(cls(e['sourceID']), MOVE.get(s, str(s)))] += 1
        w = sum(b - a for a, b in gaps); walked += w
        print(f"\n{label}: {len(gaps)} walks, {w:.0f} s; classes {sorted({cls(e['sourceID']) for e in r.events('Casts', 'Friendlies', 0, None, check=False)} & {'Monk','Druid','Warrior','Rogue','Shaman','DeathKnight','DemonHunter','Paladin','Hunter','Mage','Priest','Warlock','Evoker'})}")
        if not al:
            for g in gaps: print(f"  {g[0]:6.0f}-{g[1]:.0f} s ({g[1] - g[0]:.0f}): " + ', '.join(f"{t} {c} {n}" for t, c, n in sorted(inw[g])))
    print(f"\nall runs, {walked:.0f} s of walks: class, spell, casts in walks / in the whole key")
    for (c, n), k in tot.most_common(60 if al else 40): print(f"  {c} {n}: {k} / {every.get((c, n), '-')}")
