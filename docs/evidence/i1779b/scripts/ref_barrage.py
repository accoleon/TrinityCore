#!/usr/bin/env python3
"""Per retail cast of Possession Barrage (1284103): the target, the first burst's delay after the cast (the echo's
flight), the volleys, and the burst (1292034, amount + absorbed) on the target and on the other players."""
import json, sys, statistics as st
d = json.load(open(sys.argv[1]))
rows = []
for k in d['kills']:
    ev = k['events']
    casts = [e for e in ev if e['type'] == 'cast' and e['ability'] == 1284103]
    for i, c in enumerate(casts):
        end = casts[i + 1]['t_s'] if i + 1 < len(casts) else 1e9
        hits = [e for e in ev if e['type'] == 'damage' and e['ability'] == 1292034 and c['t_s'] <= e['t_s'] < min(end, c['t_s'] + 6)]
        if not hits:
            print(f"{k['report']}#{k['fight']} cast at {c['t_s']:.1f} on {c['target']}: no burst (kill ended)")
            continue
        amt = lambda e: (e.get('amount') or 0) + (e.get('absorbed') or 0)
        times = sorted({round(e['t_s'], 1) for e in hits})
        tgt = [amt(e) for e in hits if e['target'] == c['target']]
        oth = [amt(e) for e in hits if e['target'] != c['target']]
        players = {e['target'] for e in hits}
        rows.append(dict(kill=f"{k['report']}#{k['fight']}", t=c['t_s'], target=c['target'], delay=times[0] - c['t_s'],
                         volleys=len(times), hits=len(hits), players=len(players), total=sum(map(amt, hits)),
                         target_med=st.median(tgt) if tgt else 0, other_med=st.median(oth), other_max=max(oth), other_min=min(oth)))
for r in rows:
    print(f"{r['kill']:24} cast {r['t']:6.1f} {r['target']:26} first burst +{r['delay']:.2f}s volleys {r['volleys']} hits {r['hits']:3} "
          f"players {r['players']} total {r['total']/1e6:.2f}M target/hit {r['target_med']/1e3:.0f}k others/hit med {r['other_med']/1e3:.0f}k "
          f"({r['other_min']/1e3:.0f}-{r['other_max']/1e3:.0f}k)")
print(f"casts {len(rows)}; median first-burst delay {st.median(r['delay'] for r in rows):.2f}s; median total per cast "
      f"{st.median(r['total'] for r in rows)/1e6:.2f}M; median per hit others {st.median(r['other_med'] for r in rows)/1e3:.0f}k, "
      f"target {st.median(r['target_med'] for r in rows)/1e3:.0f}k")
