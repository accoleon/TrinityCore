"""The four others at +24 x0.7: the raid cooldowns as planned, and Healing Tide Totem moved to the second Fury of the War God (124-136 s), which has none. usage: python3 raidgap.py [DRAWS]"""
import sys
import replay as R
from choose import heavy
from plans import Plan
from final import AFTER
M = [r for r in R.RAID if r[0] != "HTT"]
R.table([((n, Plan(heavy(24), **AFTER), .7, 24), dict(draws=int(sys.argv[1]) if len(sys.argv) > 1 else 400, seed=99, raid=r)) for n, r in
         (("as planned: HTT 43, 183", R.RAID), ("HTT 124", M + [("HTT", 124)]), ("HTT 59, 189", M + [("HTT", 59), ("HTT", 189)]), ("no HTT", M))])
