"""packlen.py ARCHIVE...: the two Frigid Maulers beside Sentinel of Winter's ground and what is fought with them, by the same bounds in every archive: from the first blow on
one of the pair (its fight begins at x 4549, y -5400 to -5389) to the end of the later one's fight; the creatures in combat at that begin and the ones that joined before the end;
the members' damage in between."""
import sys, statistics as S
ALL = sys.argv[1:]
for a in ALL:
    sys.argv = ['x', a]
    for m in [m for m in sys.modules if m == 'common']: del sys.modules[m]
    from common import *
    L = []; C2 = []; D = []; none = []
    for k, v in KEYS.items():
        run, inst, st = v[1:4]
        r = c.execute("select b.begin_ms,b.end_ms from creature_combat b join unit u on u.id=b.unit where b.run_id=? and b.instance_id=? and u.entry=241872 and b.begin_x between 4544 and 4554 and b.begin_y between -5402 and -5387 and b.begin_ms>=?", (run, inst, st)).fetchall()
        r = [x for x in r if x[1]]
        if len(r) < 2: none.append(v[0]); continue
        lo, hi = min(x[0] for x in r), max(x[1] for x in r)
        n = c.execute("select count(distinct b.unit) from creature_combat b where b.run_id=? and b.instance_id=? and b.begin_ms<=? and (b.end_ms is null or b.end_ms>=?)", (run, inst, hi, lo)).fetchone()[0]
        d = c.execute(f"select sum(amount) from damage_done where run_id=? and t between ? and ? and guid in ({','.join(map(str, guids(k)))})", (run, lo, hi)).fetchone()[0] or 0
        L.append((hi - lo) / 1000); C2.append(n); D.append(d / 1e6 / ((hi - lo) / 1000))
    q = lambda x: f"median {S.median(x):.1f} (least {min(x):.1f}, most {max(x):.1f})" if x else '-'
    print(a.split('/')[-1], 'fights', len(L), '| seconds', q(L), '| creatures in it', q(C2), '| damage M a second', q(D), '| without the pair', ''.join(n[-1] for n in none))
    del c
