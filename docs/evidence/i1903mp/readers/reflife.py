#!/usr/bin/env python3
"""reflife.py: per creature of the stored Warcraft Logs runs of i1903mh, the seconds from the first to the last hit on it: count, median, 90th percentile.
A hit is a player's or pet's. The path of i1903mh's readers is put first, for its `mpc` and `RUNS`."""
import sys, pathlib, collections as C
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[2] / 'i1903mh' / 'readers'))
from logcds import mpc, RUNS, ROOT
import json
def main():
    cache = mpc.WclCache(mpc.runtime_root() / 'cache' / 'warcraftlogs'); L = C.defaultdict(list); n = 0
    for rid in RUNS:
        try:
            try: r = mpc.resolve_ref(rid, cache)
            except mpc.Fail:
                d = json.load(open(ROOT / f'.claude/worktrees/mplus-refs-den/docs/reference/mplus/den-of-nalorakk/{rid}.json')); r = mpc.resolve_ref(f"{d['wcl']['report']}#{d['wcl']['fight']}", cache)
            dm = mpc.ref_player_damage(r, 0, r.fs(r.end_ms) if r.end_ms else 2400); act, _ = r.master()
        except (mpc.Fail, OSError) as e: print('skip', rid, str(e)[:120], file=sys.stderr); continue
        n += 1; life = {}
        for v in dm.values():
            for x in v: a = life.setdefault(x[5], [x[0], x[0], 0]); a[0] = min(a[0], x[0]); a[1] = max(a[1], x[0]); a[2] += x[2]
        for k, v in life.items():
            if v[2] > 200000: L[act[int(k.split('.')[0])].get('name')].append(v[1] - v[0])
    print(f'{n} runs'); print('name\tcount\tmedian_s\tp90_s')
    for k, v in sorted(L.items()):
        v.sort()
        if len(v) >= 5: print(k, len(v), round(v[len(v) // 2], 1), round(v[int(.9 * len(v))], 1), sep='\t')
if __name__ == '__main__': main()
