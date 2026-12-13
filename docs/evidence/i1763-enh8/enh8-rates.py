#!/usr/bin/env python3
"""Per raid finder Nek'zali pull and Enhancement bot, from the slice's bots-events.sqlite: rotation casts per minute
(Combat.rotation.cast_verified + cast_unverified rows), the bot's active share (encounter_player.active_ms), its idle gaps
(Combat.metrics.idle_gap), Tremor 455622 hits and k/s, Voltaic Blaze 1259101 hits and k/s, and the mean electrocute
1252431 over the mean Crash Lightning 187874 hit (encounter_spell). Retail (YrXcwT3CxzbGtPQg#1, 156.1 s) from the archived
Warcraft Logs casts/damage dumps. args: sqlite enc:bot ..."""
import sqlite3, sys, json, collections
D = '/home/accoleon/wowmidnight/stacks/evidence-archive-2026-12-13/docs/evidence/i1763-enh6/'
SP = {188196: 'Lightning Bolt', 60103: 'Lava Lash', 17364: 'Stormstrike', 187874: 'Crash Lightning', 470057: 'Voltaic Blaze',
      197214: 'Sundering', 1218090: 'Primordial Storm', 444995: 'Surging Totem', 188443: 'Chain Lightning'}
c = json.load(open(D + 'retail-enh-casts-resources.json')); d = json.load(open(D + 'retail-enh-damage-resources.json'))
rc = collections.Counter(e['abilityGameID'] for e in c if e['type'] == 'cast' and e.get('sourceID') == 5)
def amt(e): return e.get('amount', 0) + e.get('absorbed', 0)
def rdmg(s): return [amt(e) for e in d if e['type'] == 'damage' and e['abilityGameID'] == s]
tr, vb, el, cl = rdmg(455622), rdmg(1259101), rdmg(1252431), rdmg(187874)
print('retail (156.1 s): ' + ', '.join(f"{n} {rc[s] / 156.1 * 60:.1f}/min" for s, n in SP.items())
      + f"; casts {sum(rc[s] for s in SP) / 156.1 * 60:.1f}/min; Tremor {len(tr)} hits {sum(tr) / 156.1 / 1000:.1f} k/s;"
      f" 1259101 {len(vb)} hits {sum(vb) / 156.1 / 1000:.1f} k/s; electrocute/hit {(sum(el) / len(el)) / (sum(cl) / len(cl)):.2f}")
db = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True)
for arg in sys.argv[2:]:
    enc, bot = arg.split(':')
    o, e = db.execute('select opened_ms, ended_ms from encounter where id=?', (int(enc),)).fetchone()
    dur = (e - o) / 1000
    # the encounter_player row's guid: a deleted bot's guid is reused by the next one created (the bot table renames it)
    guid = db.execute('select guid from encounter_player where encounter=? and name=?', (int(enc), bot)).fetchone()[0]
    rows = db.execute("select e.type, payload from event e where e.guid=? and e.t between ? and ? "
                      "and ((e.feature='rotation' and e.type in ('cast_verified','cast_unverified')) or (e.feature='metrics' and e.type='idle_gap'))",
                      (guid, o, e)).fetchall()
    casts = collections.Counter(json.loads(p).get('spell') for t, p in rows if t != 'idle_gap')
    idle = sum(json.loads(p).get('gap_ms', 0) for t, p in rows if t == 'idle_gap') / 1000
    present, active = db.execute('select present_ms, active_ms from encounter_player where encounter=? and name=?', (int(enc), bot)).fetchone()
    sp = {s: (h, a) for s, h, a in db.execute("select s.spell, s.hits, s.amount from encounter_spell s join encounter_player p on p.guid=s.guid "
                                               "and p.encounter=s.encounter where p.encounter=? and p.name=? and s.kind='damage' and s.amount>0", (int(enc), bot))}
    def ks(s): return sp.get(s, (0, 0))[1] / dur / 1000
    def mean(s): h, a = sp.get(s, (0, 0)); return a / h if h else 0
    ratio = mean(1252431) / mean(187874) if mean(187874) else 0
    print(f"encounter {enc} {bot} ({dur:.0f} s): " + ', '.join(f"{n} {casts[s] / dur * 60:.1f}/min" for s, n in SP.items())
          + f"; casts {sum(casts[s] for s in SP) / dur * 60:.1f}/min; active {active / present:.1%}, idle gaps {idle:.1f} s;"
          f" Tremor {sp.get(455622, (0, 0))[0]} hits {ks(455622):.1f} k/s; 1259101 {sp.get(1259101, (0, 0))[0]} hits {ks(1259101):.1f} k/s;"
          f" electrocute/hit {ratio:.2f}")
