"""Replays the keystone run's changed between-pull decisions over the recorded +24 parties of a bots-events database, from the
key start to The Hoardmonger's pull (`split.py`'s window), wipes left out.

usage: replay.py DB RUN [--pulls]

  loot stand  (4 s after the pack's `cleared`) less the seconds a creature still hit or was hit in it.
  walk on     `BotDungeonPrepRules::LeavesLeftover` asked every 0.5 s of the fight before each pack's last kill: a creature's
              health is the damage it still takes until its death (Combat.damage done rows plus `white` rows spread over the
              entry's living creatures), its loss a second the rule's smoothed rate; the members' health is the last `taken`
              row's, or the last heal's. The seconds saved are the lead over the last kill, at most the recorded time from
              `pulling` to the next damage. The rest of the conditions (a boss, a creature not fighting yet) are read from the
              kill rows; the healers' `ready` and the buffs are read from the next pull row (`healers_not_ready`) and a
              healer hold that follows.
  buff wait   a top-up after a resurrection that began with a raid buff missing: its seconds past 8 (the longest median a
              top-up without a missing buff takes to heal the member), the buff being cast again 3 s after the first cast
              missed it; and a healer hold whose waited-on members all stand at full health and are no healer (a missing
              buff): its seconds past 3.
Pulls worse: a walk on whose lowest member health at the lead is under the lowest at the recorded pull row by 10 points or
more, or whose tank is under 80%.
"""
import collections, json, sqlite3, statistics, sys
from split import parties, classify

WITHIN = 4.0


def main():
    db, run = sys.argv[1], int(sys.argv[2])
    c = sqlite3.connect(f'file:{db}?mode=ro', uri=True)
    P = parties(c, run); tot = collections.defaultdict(list)
    print('| party | pulls | loot stand s | walk on s | walked on pulls | refused: health | worse pulls | buff wait s |')
    print('|---' * 8 + '|')
    for sfx in sorted(P):
        r = classify(c, run, sfx, P[sfx])
        if not r: continue
        t0, end = P[sfx], r['n']
        mem = dict(c.execute("select guid, name from bot where name like ?", ('%' + sfx,))); q = ','.join(map(str, mem))
        rows = [x for x in r['rows'] if x[0] < end]
        kills = {}
        for t, g, f, ty, x, y, p in rows:
            if ty == 'kill' and p.get('guid'): kills.setdefault(p['guid'], t)
        hits = collections.defaultdict(list); hp = collections.defaultdict(list); alldmg = []
        for t, g, ty, p in c.execute(f"select t, guid, type, payload from event where run_id=? and guid in ({q}) and subsystem='Combat' "
                                     "and ((feature='damage' and type in ('done','taken','white')) or (feature='heal' and type='done')) and t between ? and ? order by t",
                                     (run, t0, t0 + end * 1000)):
            t = (t - t0) / 1000; p = json.loads(p)
            if ty == 'done' and 'target_guid' in p and p.get('target_entry'): hits[p['target_guid']].append((t, p['amount'])); alldmg.append(t)
            elif ty == 'taken':
                if p.get('max_hp'): hp[g].append((t, 100.0 * p['hp'] / p['max_hp']))
                alldmg.append(t)
            elif ty == 'white': alldmg.append(t)
        def pct(g, t):
            last = [v for u, v in hp[g] if u <= t and u > t - 20]
            return last[-1] if last else 100.0
        wiped = lambda t: 0 <= int(t) < end and r['cls'][int(t)] in ('wipe', 'dead')
        cleared = [(t, p) for t, g, f, ty, x, y, p in rows if f == 'pull' and ty == 'pull' and p.get('result') == 'cleared']
        pulls = [(t, p) for t, g, f, ty, x, y, p in rows if f == 'pull' and ty == 'pull' and p.get('result') == 'pulling']
        loot = walk = buff = 0.0; led = refused = worse = 0; held = None
        for t, _ in cleared:
            if wiped(t): continue
            nxt = next(((u, p) for u, p in pulls if u >= t - 0.1), None)
            fight = max([d for d in alldmg if t <= d <= t + 4], default=t)
            loot += max(0.0, 4.0 - (fight - t)) if fight - t < 3.5 else 0.0
            if not nxt or nxt[0] - t > 60: continue
            lastkill = max([k for k in kills.values() if k <= t + 0.5], default=None)
            if lastkill is None or t - lastkill > 3 or wiped(lastkill): continue
            pack = [g for g, k in kills.items() if lastkill - 60 < k <= lastkill and hits.get(g)]
            lead = None; best = 0
            rate = {}; samples = collections.Counter(); prev = {}
            s = lastkill - 12
            while s < lastkill:
                alive = [g for g in pack if kills[g] > s and hits[g][0][0] <= s]
                death = 0.0
                for g in alive:
                    left = sum(a for u, a in hits[g] if s < u <= kills[g] + 0.2)
                    if g in prev:
                        inst = max(0, prev[g] - left) * 2
                        rate[g] = inst if not samples[g] else rate[g] * 0.7 + inst * 0.3
                        samples[g] += 1
                    prev[g] = left
                    death = -1 if death < 0 or samples[g] < 4 or rate.get(g, 0) <= 0 else max(death, left / rate[g])
                waiting = [g for g in pack if kills[g] > s and hits[g][0][0] > s]
                if alive and not waiting and 0 <= death <= WITHIN:
                    tank = pct(r['tank'], s); low = min([pct(g, s) for g in mem if g != r['tank']])
                    if tank >= 70 and low >= 60: lead = lastkill - s; break
                    best = 1
                s += 0.5
            if lead is None: refused += best; continue
            if nxt[1].get('healers_not_ready') or nxt[1].get('entry') == 241812: continue
            hold = any(f == 'pull' and ty == 'healer_hold' and p.get('result') == 'held' and t <= u <= nxt[0] for u, g, f, ty, x, y, p in rows)
            if hold: continue
            contact = min([d for d in alldmg if d >= nxt[0]], default=nxt[0])
            gain = min(lead, max(0.0, contact - nxt[0]))
            walk += gain; led += 1
            at = lastkill - lead
            low = min([pct(g, at) for g in mem]); lowp = min([pct(g, nxt[0]) for g in mem])
            if pct(r['tank'], at) < 80 or low < lowp - 10: worse += 1
            if '--pulls' in sys.argv:
                print(f"    {sfx} pull {nxt[1]['pull_n']} last kill {lastkill:.1f} lead {lead:.1f} saved {gain:.1f} lowest {low:.0f}% (recorded pull {lowp:.0f}%)")
        # the waits for a raid buff
        res = None
        for t, g, f, ty, x, y, p in rows:
            if f == 'recovery' and ty == 'resume_state' and p.get('state') == 'top_up' and p.get('buffs_missing') and not p.get('wipe'): res = t
            elif f == 'recovery' and ty == 'resume_state' and p.get('state') == 'go' and res is not None:
                buff += max(0.0, t - res - 8)
                res = None
            elif f == 'pull' and ty == 'healer_hold' and p.get('result') == 'held':
                names = p.get('waiting', '').split(', ')
                held = (t, all('0% mana 100% health' in w and not w.startswith('Kukokarn') for w in names))
            elif f == 'pull' and ty == 'healer_hold' and p.get('result') in ('ready', 'gave_up') and held:
                if held[1]: buff += max(0.0, t - held[0] - 3)
                held = None
        print(f"| {sfx} | {len(cleared)} | {loot:.0f} | {walk:.0f} | {led} | {refused} | {worse} | {buff:.0f} |")
        for k, v in dict(pulls=len(cleared), loot=loot, walk=walk, led=led, refused=refused, worse=worse, buff=buff).items(): tot[k].append(v)
    m = lambda k: statistics.mean(tot[k])
    print(f"| mean | {m('pulls'):.1f} | {m('loot'):.0f} | {m('walk'):.0f} | {m('led'):.1f} | {m('refused'):.1f} | {m('worse'):.1f} | {m('buff'):.0f} |")


main()
