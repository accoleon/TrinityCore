"""Per-spell damage shares of one bot in an encounter report JSON (all rows, pets included) beside a Warcraft Logs ability-share
list (`wclbreak.py` output section). usage: python3 -I share_vs_wcl.py <pull.json> <player> <wcl breakdown txt> <section header regex>"""
import json, re, sys
d = json.load(open(sys.argv[1])); who = sys.argv[2]
rows = [r for r in d['spells'] if r['player'] == who and r['kind'] == 'damage']
total = sum(r['amount'] for r in rows)
ref, on = {}, False
for line in open(sys.argv[3]):
    if line.startswith('=='):
        on = bool(re.search(sys.argv[4], line)); continue
    m = re.match(r'\s+(\d+) (.+?)\s+([\d.]+)%', line)
    if on and m: ref[int(m.group(1))] = (m.group(2), float(m.group(3)))
print(f'{who}: {total} damage over {len(rows)} spell rows')
print(f'{"spell":>8} {"name":30} {"bot%":>6} {"retail%":>7}')
seen = set()
for r in sorted(rows, key=lambda r: -r['amount']):
    sp = r['spell']; seen.add(sp)
    src = '' if not r.get('source_entry') else f' (pet {r["source_entry"]})'
    print(f'{sp:>8} {(r["name"] + src)[:30]:30} {100 * r["amount"] / total:6.1f} {ref.get(sp, ("", 0.0))[1] if sp in ref else "":>7}')
for sp, (n, v) in ref.items():
    if sp not in seen: print(f'{sp:>8} {n[:30]:30} {"-":>6} {v:7.1f}')
