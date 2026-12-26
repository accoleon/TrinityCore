"""updates.py ARCHIVE: each minute of the wave by the wall clock: distinct milliseconds at which a row was written (samples, damage, events; the parties' maps write at different ones, so this is no count of world updates), and the longest time without any row of any party."""
import sqlite3, sys, datetime, collections
c = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True); T = set()
for t in ('member_sample', 'creature_sample', 'damage_taken', 'damage_done', 'event_row'): T |= {x for x, in c.execute(f'select distinct t from {t}')}
lo = c.execute('select min(started_ms) from keystone_run').fetchone()[0]; T = sorted(x for x in T if x >= lo); M = collections.Counter(x // 60000 for x in T); G = collections.defaultdict(int)
for a, b in zip(T, T[1:]): G[a // 60000] = max(G[a // 60000], b - a)
print('minute, moments with a row, longest ms without one'); print('\n'.join(f"{datetime.datetime.fromtimestamp(m * 60):%H:%M} {n} {G[m]}" for m, n in sorted(M.items())))
