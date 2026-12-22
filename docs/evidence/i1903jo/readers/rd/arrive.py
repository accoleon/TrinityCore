"""arrive.py PKL..: each member's yards from the tank's stand at -6, 0, +4 s and the second it is within 12 yd of the tank; the party's approach rows."""
from common import *
import math,subprocess
W=[]
for f in sys.argv[1:]:
  for s,P in pickle.load(open(f,'rb')).items():
    tr={}
    for x in P['other']:
        if x[3].get('x') is not None and x[2] in('spacing.posture','position','steer.start') : tr.setdefault(x[1],[]).append((x[0],x[3]['x'],x[3]['y']))
    print(s, {k:len(v) for k,v in tr.items()})
