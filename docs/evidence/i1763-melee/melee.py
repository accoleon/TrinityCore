"""Per melee damage dealer per Nek'zali pull (encounter 3470) in a bots-events database:
- echo_s: seconds its assist target was an Echo of Jawae (263050);
- stall_s: of those, seconds out of melee reach and not moving (stand_sample every 5 s: position unchanged since the
  previous sample by < 0.5 yd and its distance to the Echo's centre > the Echo melee reach, 8.3 yd + 0.5) x 5;
- white/min: white swings on an Echo per minute of echo_s;
- walk_in_reach_s: encounter move rows (melee/reach stand walks, at most one per second) issued while the bot's last
  stand_sample (<= 5 s old) says boss_in_reach and its target is the boss: seconds walking with the boss in reach;
- detour_in_reach_s: of those, the walks detoured round the no-go disk (the rim waypoints).
usage: melee.py <bots-events.sqlite> [encounter ids...]"""
import sqlite3, json, sys, math, collections
db = sys.argv[1]
only = set(int(a) for a in sys.argv[2:])
c = sqlite3.connect(f'file:{db}?mode=ro', uri=True)
MELEE_SPECS = {70: 'Ret', 71: 'Arms', 72: 'Fury', 103: 'Feral', 263: 'Enh', 251: 'FrostDK', 252: 'Unholy', 259: 'Assa', 260: 'Outlaw', 261: 'Sub', 269: 'WW', 255: 'Surv', 577: 'Havoc'}
ECHO = 263050
REACH = 8.32 + 0.5
for enc, o, e, res in c.execute('select id, opened_ms, ended_ms, result from encounter where encounter_id=3470 order by id').fetchall():
    if only and enc not in only:
        continue
    if (e - o) < 10000:
        continue
    players = c.execute('select guid, name, spec from encounter_player where encounter=?', (enc,)).fetchall()
    tot = collections.Counter()
    tot_detour = collections.Counter()
    print(f'encounter {enc} {res} {(e - o) / 1000:.1f} s')
    print(f'  {"bot":14} {"spec":6} {"echo_s":>7} {"stall_s":>7} {"white":>6} {"white/min":>9} {"walk_in_reach_s":>15} {"detour_in_reach_s":>17}')
    for g, name, spec in players:
        if spec not in MELEE_SPECS:
            continue
        rows = c.execute("select t, feature, type, payload from event where guid=? and t between ? and ? and ((feature='target' and type='assist') or (feature='encounter' and type in ('stand_sample','move','stand')) or (feature='damage' and type='white') or (feature='spacing' and type='posture')) order by t", (g, o, e)).fetchall()
        tgt = None; tgt_since = None; echo_ms = 0; stall = 0; white = 0; walk = 0
        prev = None; last_ss = None; echo_pos = {}
        for t, f, ty, p in rows:
            p = json.loads(p)
            if f == 'target' and p.get('what') == 'attack':
                if tgt == ECHO and tgt_since is not None:
                    echo_ms += t - tgt_since
                tgt = p.get('entry'); tgt_since = t
            elif f == 'target' and p.get('what') == 'drop':
                if tgt == ECHO and tgt_since is not None:
                    echo_ms += t - tgt_since
                tgt = None; tgt_since = None
            elif f == 'spacing' and p.get('what') == 'geometry' and p.get('target') == 'Echo of Jawae':
                echo_pos[p['target_guid']] = (p['target_x'], p['target_y'])
                echo_pos['last'] = (p['target_x'], p['target_y'])
            elif f == 'damage' and ty == 'white' and p.get('target_entry') == ECHO:
                white += 1
            elif f == 'encounter' and ty == 'stand_sample':
                pos = (p['x'], p['y'])
                if tgt == ECHO and prev and 'last' in echo_pos:
                    ex, ey = echo_pos['last']
                    if math.dist(pos, prev) < 0.5 and math.dist(pos, (ex, ey)) > REACH:
                        stall += 5
                prev = pos; last_ss = (t, p)
            elif f == 'encounter' and ty == 'move' and p.get('why') in ('melee', 'reach'):
                if last_ss and t - last_ss[0] <= 5000 and last_ss[1].get('boss_in_reach') and tgt not in (ECHO, None) and tgt == 259927:
                    walk += 1
                    if p.get('detoured'):
                        tot_detour[name] += 1
        if tgt == ECHO and tgt_since is not None:
            echo_ms += e - tgt_since
        echo_s = echo_ms / 1000
        wpm = white / (echo_s / 60) if echo_s > 0 else 0
        print(f'  {name:14} {MELEE_SPECS[spec]:6} {echo_s:7.1f} {stall:7d} {white:6d} {wpm:9.1f} {walk:15d} {tot_detour[name]:17d}')
        tot['echo_s'] += echo_s; tot['stall'] += stall; tot['white'] += white; tot['walk'] += walk
    wpm = tot['white'] / (tot['echo_s'] / 60) if tot['echo_s'] else 0
    print(f'  {"total":14} {"":6} {tot["echo_s"]:7.1f} {tot["stall"]:7d} {tot["white"]:6d} {wpm:9.1f} {tot["walk"]:15d} {sum(tot_detour.values()):17d}')
