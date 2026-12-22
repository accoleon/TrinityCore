"""gap.py: damage a second of a Feral / an Outlaw in the first 10 s and at 10-40 s of a stand by creatures alive: references (scaled to our attack power) and our archives."""
from lib import *
AP = {"Feral": float(os.environ.get("AP_FERAL", 0)), "Outlaw": float(os.environ.get("AP_OUTLAW", 0))}
if __name__ == "__main__":
    for spec in FULL:
        rs = ref_runs(spec); a0 = AP[spec] or med([r.ap for r in rs])
        print(f"\n{spec}: {len(rs)} reference fights; keys {sorted(r.key for r in rs)}; attack power median {med([r.ap for r in rs]):.0f} (scaled to {a0:.0f}); item level {med([r.ilvl for r in rs]):.0f} ({min(r.ilvl for r in rs):.0f}-{max(r.ilvl for r in rs):.0f})")
        RS = [s for r in rs for s in stands(r)]; OS = [s for r in our_runs(spec) for s in stands(r)]
        print(f"  stands: references {len(RS)}, ours {len(OS)}")
        for lo, hi in ((0, 10), (10, 40)):
            W = [(n, d * a0 / s.q.ap, s, l) for n, d, s, l in windows(RS, lo, hi)]; O = windows(OS, lo, hi)
            for b in BINS:
                r = [d / 1e3 for n, d, s, l in W if bin_of(n) == b]; o = [d / 1e3 for n, d, s, l in O if bin_of(n) == b]; rn = med([n for n, *_ in W if bin_of(n) == b]); on = med([n for n, *_ in O if bin_of(n) == b])
                print(f"  {lo:2d}-{hi} s, {b[0]:2d}-{b[1]:2d} alive: references n={len(r):3d} from {len({s.q.label for n, d, s, l in W if bin_of(n) == b}):2d} fights, alive {rn:4.1f}, quarters {med(r, .25):5.0f} {med(r):5.0f} {med(r, .75):5.0f} | ours n={len(o):3d} alive {on:4.1f}, {med(o, .25):5.0f} {med(o):5.0f} {med(o, .75):5.0f} | ours/ref median {med(o) / med(r) if o and r else float('nan'):.2f}")
