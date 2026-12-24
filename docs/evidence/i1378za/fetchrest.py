#!/usr/bin/env python3
"""Reads the Wowhead pages of the zone page's hostile creatures into the page cache, one at a time: fetchrest.py <npcs.json>"""
import json, gzip, sys, time
sys.path.insert(0, '/home/accoleon/wowmidnight/tools/lib')
import pageload
from pathlib import Path
C = Path('/home/accoleon/wowmidnight-runtime/cache/wowhead/npc')
# prey targets, prey ambushers and summoned helpers have no camp
NOT = (set(range(246438, 246989)) | set(range(247333, 247371)) | (set(range(253562, 253924)) - {253680, 253694, 253695, 253696, 253697, 253712, 253715, 253716, 253756, 253757, 253760, 253761, 253764, 253765}) | {246605, 252788, 261346, 261349, 268430, 268431, 268752, 268753, 268754, 268755, 268756, 268758, 268759, 271689})
d = [n for n in json.load(open(sys.argv[1])) if (n.get('react') or []) == [-1, -1] and n['id'] >= 235000 and n['id'] not in NOT
     and not n['name'].startswith(('Summoned ', 'Dead ', 'Slain '))]
d.sort(key=lambda n: (n.get('minlevel') in (None, 9999), n['id'] < 236000, n['id']))
d = [n['id'] for n in d if not ((C / ('%d.html.gz' % n['id'])).exists() and (C / ('%d.html.gz' % n['id'])).stat().st_size > 5000)]
print(len(d), 'to read', flush=True)
for i in d:
    st, fin, hd, body = pageload.plain_fetch('https://www.wowhead.com/npc=%d' % i)
    if st != 200 or len(body) < 5000:
        sys.exit('stop: %s for %d' % (st, i))
    (C / ('%d.html.gz' % i)).write_bytes(gzip.compress(body.encode()))
    print(i, len(body), 'g_mapperData' in body, flush=True)
    time.sleep(5)
print('done')
