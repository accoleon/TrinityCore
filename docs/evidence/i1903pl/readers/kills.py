"""kills.py: the projected against the real time to kill, over the recorded gathers a decision was made for that ended in a kill: by set, creatures, major cooldowns ready at the stand."""
import facts as X, base as B, statistics as S
R = B.R
def rows(L, sets):
    F = [f for f in R.load(*sets) if not f['o'].get('free') and f['o']['outcome'] == 'kill' and not f['deaths']]; out = []
    for f in F:
        T = R.targets(f)
        if not T: continue
        x, o = X.project(L, f, T, cut=False)
        end = max(l[1] for l in f['life'].values() if l[2] in R.SEED)
        if o[2] > 0 and end > 5: out.append((f, o[2], end))
    return out
if __name__ == '__main__':
    R.health(R.load("no", "nb", "mj"))
    for name, L in (('head', X.lib('head', X.HEAD)), ('tree', X.lib('tree'))):
     for s in (('nb', 'mj'), ('no',)):
        V = rows(L, s); print('==', name, '+'.join(s), 'gathers', len(V))
        def line(n, v):
            if v: q = sorted(e / p for f, p, e in v); print(f'{n:34} {len(v):3} | projected {S.mean(p for f, p, e in v):5.1f} s, seen {S.mean(e for f, p, e in v):5.1f} s | seen over projected: median {q[len(q) // 2]:.2f}, quarter {q[len(q) // 4]:.2f} to {q[3 * len(q) // 4]:.2f}')
        line('all', V)
        for b in ('1-4', '5-7', '8-11', '12+'): line('creatures ' + b, [v for v in V if R.band(R.size(v[0])) == b])
        for a, b in ((-1, .01), (.01, .5), (.5, .9), (.9, 1.1)): line(f'majors ready {max(a, 0):.2f} to {min(b, 1):.2f}', [v for v in V if a < v[0]['d']['burst_ready'] <= b])
        line('haste counted', [v for v in V if v[0]['d']['lust']]); line('beside a fight', [v for v in V if v[0]['d']['beside']]); line('alone', [v for v in V if not v[0]['d']['beside']])
