"""cast_sizes.py: ../i1903fi/sizes.py's gathers of route pulls 1-9 and 10-12 for the median party at +15, +20 and +24, before this branch and with its rule, and the alternatives."""
import castlib as C, sys
from castlib import P
import importlib.util
sp = importlib.util.spec_from_file_location("fisizes", C.FI / "sizes.py"); Z = importlib.util.module_from_spec(sp); sp.loader.exec_module(Z); 
def never(*a):
    r = C.project(*a); return r if r[0] is not None else (999.0, 0.0, 0, 0.0)      # not killed within the horizon: refused
Z.project = never
EARLY = [x[:5] + (0,) for x in C.STOPS]
if __name__ == "__main__":
    for key in (15, 20, 24):
        for heal in (204, 245, 290):
            print(f"+{key}, healing {heal}k")
            for name, ver, kw in (("before", "new", {}), ("casts counted, most health struck first", "health", {}), ("this branch: casters struck first", "cast", {}), ("and the tank's stops on the walk", "cast", dict(stops=EARLY)), ("no stops at all", "cast", dict(stops=[]))):
                C.setup(key, **kw); t = 0; o = []
                for part in Z.UNITS:
                    r, s = Z.run(ver, part, heal); t += s; o.append(f"{part}: " + ", ".join(f"{p} = {n} in {k} s{' ' + f if f else ''}" for p, n, k, f, _ in r))
                print(f"  {name:42s}{t:4d} s  " + " | ".join(o))
