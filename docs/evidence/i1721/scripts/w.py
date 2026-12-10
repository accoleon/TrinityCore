import sys, json
sys.path.insert(0, "/home/accoleon/wowmidnight/tools/lib")
import wcl
W = wcl.Wcl("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs")
def q(s, cache=True): return W.query(s, cache=cache)
