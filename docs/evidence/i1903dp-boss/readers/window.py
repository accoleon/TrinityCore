"""window.py ARCHIVE.sqlite[.zst]: per key of the Blood party the third gather and the pull of The Hoardmonger, seconds 200 to 360, beside log 26968381."""
import json, sqlite3, subprocess, sys, tempfile, statistics as st
from pathlib import Path
p = sys.argv[1]; tmp = tempfile.TemporaryDirectory()
if p.endswith('.zst'): subprocess.run(['zstd', '-dqf', p, '-o', tmp.name + '/a.sqlite'], check=True); p = tmp.name + '/a.sqlite'
q = sqlite3.connect(f'file:{p}?mode=ro', uri=True); NAME = {241808: 'Matriarch', 241809: 'Yearling', 241813: 'Gatherer', 241814: 'Tender', 245855: 'Spirit', 241812: 'Hoardmonger', 245567: 'Effigy'}
D = []
PATH = [(4167, -5071), (4162, -5091), (4161, -5116), (4168, -5133), (4194, -5152)]    # 11000565's way


def on_path(x, y, yd=10):
    """Whether a Spirit of Hunger entered combat on 11000565's way (the spawn id is on no combat row)."""
    for (ax, ay), (bx, by) in zip(PATH, PATH[1:]):
        k = max(0, min(1, ((x - ax) * (bx - ax) + (y - ay) * (by - ay)) / ((bx - ax) ** 2 + (by - ay) ** 2)))
        if (x - ax - k * (bx - ax)) ** 2 + (y - ay - k * (by - ay)) ** 2 <= yd * yd:
            return True
    return False


print('log 26968381: draw 203, boss 246 (first blow 245), 4 to 8 alive beside it in the seven logs, no Spirit, healer mana 84 to 100 %')
for i, k, s in q.execute('select instance_id,id,started_ms from keystone_run where map=2825 order by instance_id').fetchall():
    T = lambda t: (t - s) / 1000; M = dict(q.execute('select guid,name from keystone_member where keystone_run=?', (k,))); heal = q.execute('select guid from keystone_member where keystone_run=? and spec in(65,264)', (k,)).fetchone()[0]
    ev = [(T(t), y, json.loads(x)) for t, y, x in q.execute("select t,type,payload from event_row where instance_id=? and feature='pull' and type in('chain','add','kill','leftover','patrol_pass','walk_plan') order by t", (i,))]
    ch = [(t, d) for t, y, d in ev if y == 'chain' and d.get('chain') == 2147725460]
    at = lambda r: next((round(t) for t, d in ch if d['result'] == r), None)
    B = q.execute('select min(t) from damage_done where instance_id=? and target in(select id from unit where entry=241812)', (i,)).fetchone()[0]
    end = 360 if not B else T(B); alive = []
    if B:
        for u, e in q.execute('select u.id,u.entry from creature_combat c join unit u on u.id=c.unit where c.instance_id=? and u.entry<>241812 and c.begin_ms<=? and (c.end_ms is null or c.end_ms>?)', (i, B, B)).fetchall():
            h = q.execute('select hp,max_hp from creature_sample where unit=? and instance_id=? and t between ? and ? order by abs(t-?) limit 1', (u, i, B - 3000, B + 3000, B)).fetchone()
            if h and h[0]: alive.append(f"{NAME.get(e, e)} {100 * h[0] / h[1]:.0f}")
    joined = [round(T(b)) for b, x, y in q.execute('select c.begin_ms,c.begin_x,c.begin_y from creature_combat c join unit u on u.id=c.unit where c.instance_id=? and u.entry=245855 order by 1', (i,)) if on_path(x, y)]
    sp = [(round(T(b)), e and round(T(e))) for b, e in q.execute('select c.begin_ms,c.end_ms from creature_combat c join unit u on u.id=c.unit where c.instance_id=? and u.entry=245855 order by 1', (i,))]
    dead = [round(T(t)) for t, g in q.execute('select t,guid from damage_taken where instance_id=? and killed=1 and t<=? order by t', (i, s + 360000)) if g in M]
    mana = [(round(t), round(d['healer_mana_pct'])) for t, y, d in ev if y == 'leftover' and d.get('healer_mana_pct', -1) > 0 and 200 < t <= end + 5]
    why = {}
    for t, y, d in ev:
        if y == 'leftover' and d.get('result') == 'refused' and 200 < t <= end: why.setdefault(d['why'].replace('4294967295:', ''), []).append(round(t))
    cl = [round(t) for t, y, d in ev if y == 'kill' and d.get('spawn_id') in (11000505, 11000535, 11000529, 11000525, 11000530)]
    dm = [sum(x or 0 for x, in q.execute('select amount from damage_done where instance_id=? and t>=? and t<?', (i, s + 1000 * a, s + 1000 * a + 30000))) / 1e6 for a in range(180, 360, 30)]; D.append(dm)
    print(f"key {i}: draw {at('draw')} stand {at('stand')} gathered {at('gathered')} | boss first struck {B and round(T(B))} with {alive} | 11000565 {joined}, Spirits fought {sp} | gather's creatures dead {cl} | deaths {dead} | healer mana {mana[:1]} .. {mana[-1:]} | refused {why} | M per 30 s from 180: {[round(x) for x in dm]}")
print('median M per 30 s from 180:', [round(st.median(x)) for x in zip(*D)])
