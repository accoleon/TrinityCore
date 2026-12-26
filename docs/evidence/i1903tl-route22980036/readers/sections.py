"""sections.py REPORT_DIR: the i1903sx reader. Per place, seconds more than log 22980036 (fight, out of combat,
wiped), median and worst of the route's keys that finished the place, and the three largest places."""
import json, statistics as S, sys
r = json.load(open(sys.argv[1] + '/report.json'))
bosses = {'The Hoardmonger', 'Sentinel of Winter', 'Nalorakk'}
for route, ref in (('log-22980036', '22980036'), ('blood', '22980036')):
    log = {p['place']: p for p in r['logs'][ref]['split']}
    for name, st in r['sets'].items():
        keys = [k for k in st['keys'] if k['route'] == route]
        print(f"## {route} {name}: keys {[k['key'] for k in keys]}   (lost s: fight / out of combat / wiped / total, median; worst total; keys that finished the place)")
        rows = []
        for place, o in log.items():
            fin = [p for k in keys for p in k['split'] if p['place'] == place and p['finished']]
            if not fin: print(f"   {place:22} no key finished it"); continue
            part = {x: S.median(p[x] for p in fin) - o[x] for x in ('fight', 'out', 'wiped')}
            tot = [sum(p[x] - o[x] for x in ('fight', 'out', 'wiped')) for p in fin]
            rows.append((S.median(tot), place))
            print(f"   {place:22} {part['fight']:+5.0f} / {part['out']:+5.0f} / {part['wiped']:+5.0f} / {S.median(tot):+5.0f}; worst {max(tot):+5.0f}; {len(fin)}")
        print(f"   sum of the medians {sum(t for t, _ in rows):+.0f}; largest: " + ", ".join(f"{p} {t:+.0f}" for t, p in sorted(rows, reverse=True)[:3]))
