"""Every Bloodlust-class cast of the cached Den of Nalorakk Mythic+ fights: where, on what, with what, and the debuff's end.
Run: uv run --with 'click>=8.5,<9' python ref_lust.py [CODE#FIGHT ...]"""
import sys, bisect, collections
sys.path.insert(0, __file__.rsplit('/', 1)[0])
from refs import load
LUST = {2825: 'Bloodlust', 32182: 'Heroism', 80353: 'Time Warp', 390386: 'Fury of the Aspects', 264667: 'Primal Rage', 466904: "Harrier's Cry", 272678: 'Primal Rage',
        178207: 'Drums', 230935: 'Drums', 309658: 'Drums', 381301: 'Drums', 444257: 'Drums', 1243972: 'Drums', 1264426: ''}
LUST.pop(1264426)
BOSS = {241812: 'The Hoardmonger', 244100: 'Sentinel of Winter', 246404: 'Nalorakk'}
FIGHTS = ['g1yVTahJpmx7ndZk#33', 'Rq8vjW6TXLaMwYPA#1', '8AfJQyt2FxjqMhZD#1', 'KdxzMVGT7PgJZ4LW#4', 'VqtQ1w4mBkYLD68A#29', 'YPxmLq9wt4nN1T3J#2',
          'dM7pHWa8mqxTt3YF#6', 'WQF7rcwfZVyp1YnP#17', 'PfMdhJbxkW6TZc79#3', '7bgyV9AHT4dYB2vm#6', 'F9KGH1hPvJgz4TDq#2', 'mA2MzHGwb9pFTZKC#1',
          'JbjgCnQzK3Bdmw27#4', 'cwLhNPzBGQpjYg9J#7', 'VjyrDAmF1vga4ptR#5', '2G3CADVbzPkTR1YM#22']
CD = {'Incarnation: Avatar of Ashamane','Berserk','Avatar','Colossus Smash','Bladestorm','Adrenaline Rush','Ascendance','Invoke Niuzao, the Black Ox',
      'Combustion','Icy Veins','Arcane Surge','Trueshot','Bestial Wrath','Call of the Wild','Coordinated Assault','Recklessness','Metamorphosis','Avenging Wrath',
      'Dark Transformation','Apocalypse','Pillar of Frost','Doom Winds','Feral Spirit','Fire Elemental','Stormkeeper','Dragonrage','Celestial Alignment',
      'Incarnation: Chosen of Elune','Shadow Blades','Kingsbane','Deathmark','Power Infusion','Voidform','Summon Darkglare','Summon Demonic Tyrant',
      'Summon Infernal','Storm, Earth, and Fire','Invoke Xuen, the White Tiger','Zenith','Tiger\'s Fury','Surging Totem','Potion of Recklessness','Light\'s Potential'}
def main():
    mpc = load(); C = mpc.WclCache(mpc.runtime_root() / 'cache' / 'warcraftlogs')
    for sel in sys.argv[1:] or FIGHTS:
        try: ref = mpc.resolve_ref(sel, C); pl = ref.players()
        except mpc.Fail as e: print('##', sel, e); continue
        actors, ab = ref.master(); own = ref.owner(); fr = set(pl) | set(own)
        lvl = (ref.record.get('mythic_level') if ref.record else None)
        casts = [e for e in ref.events('Casts', 'Friendlies', check=False, extra_ok=True) if e['type'] == 'cast']
        off = (ref.record.get('clock') or {}).get('fight_start_minus_run_start_s') if ref.record else None
        dd = [e for e in ref.events('DamageDone', 'Friendlies', check=False) + ref.events('DamageTaken', 'Enemies', check=False)
              if e['type'] == 'damage' and e.get('sourceID') in fr and actors.get(e.get('targetID'), {}).get('type') == 'NPC']
        dd.sort(key=lambda e: e['timestamp'])
        ts = [ref.fs(e['timestamp']) for e in dd]
        segs = []
        for t in ts:
            if segs and t - segs[-1][1] <= 8: segs[-1][1] = t
            else: segs.append([t, t])
        gathers = [g['stand'] for g in mpc.ref_gathers(ref, 7) if g['stand']]
        first = {}; last = {}
        for e, t in zip(dd, ts):
            k = (e['targetID'], e.get('targetInstance', 0)); first.setdefault(k, t); last[k] = t
        bosses = {n: [min(first[k] for k in first if actors[k[0]].get('gameID') == g), max(last[k] for k in last if actors[k[0]].get('gameID') == g)]
                  for g, n in BOSS.items() if any(actors[k[0]].get('gameID') == g for k in first)}
        print(f"## {sel} +{lvl} length {ref.fs(ref.end_ms or 0):.0f} s, key start {-off if off is not None else '?'} s; damage cached {ts[0] if ts else 0:.0f}-{ts[-1] if ts else 0:.0f} s; "
              + ', '.join(f"{n} {a:.0f}-{b:.0f}" for n, (a, b) in bosses.items()))
        prev = None
        lusts = [e for e in casts if e.get('abilityGameID') in LUST]
        for i, e in enumerate(lusts):
            t = ref.fs(e['timestamp'])
            if prev is not None and t - prev < 5: continue
            live = [k for k in first if first[k] <= t + 3 and last[k] >= t]
            seg = next((s for s in segs if s[0] - 5 <= t <= s[1] + 5), None)
            stand = [g for g in gathers if g <= t + 5]
            names = collections.Counter(actors[k[0]].get('name') for k in live)
            b = [n for n, (x, y) in bosses.items() if x - 5 <= t <= y]
            near = [(round(ref.fs(c['timestamp']) - t, 1), pl[c['sourceID']]['spec'].split('-')[1], ab.get(c['abilityGameID'], c['abilityGameID'])) for c in casts
                    if c.get('sourceID') in pl and abs(ref.fs(c['timestamp']) - t) <= 10 and (ab.get(c['abilityGameID']) in CD or 'Potion' in str(ab.get(c['abilityGameID'])))]
            nxt = next((ref.fs(x['timestamp']) for x in lusts[i + 1:] if ref.fs(x['timestamp']) - t > 5), None)
            hp = ''
            if b:
                g = [k for k in live if actors[k[0]].get('name') == b[0]]
                h = ref.near(f'{g[0][0]}.{g[0][1]}', t, 5) if g else None
                hp = f" boss at {h[4] * 100 / h[5]:.0f}%" if h and h[5] else ''
            print(f"  {t:7.1f} s (key {t + (off or 0):6.1f}) {LUST[e['abilityGameID']]} by {pl.get(e.get('sourceID'), {}).get('spec', '?')}: "
                  f"{'BOSS ' + b[0] + hp + f' +{t - bosses[b[0]][0]:.1f} s' if b else 'trash'}; {len(live)} enemies {dict(names)}; "
                  f"in the fight {t - seg[0] if seg else -1:.1f} s, fight left {seg[1] - t if seg else -1:.0f} s; since stand {t - stand[-1] if stand else -1:.1f} s; "
                  f"last of these dies +{max((last[k] for k in live), default=t) - t:.0f} s; Sated to {t + 600:.0f}, ready before this cast "
                  f"{(t - prev - 600) if prev is not None else t:.0f} s; next cast {nxt}")
            print('       within 10 s:', '; '.join(f"{a:+.1f} {s} {n}" for a, s, n in near))
            prev = t
if __name__ == '__main__': main()
