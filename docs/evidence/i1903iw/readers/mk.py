"""mk.py OUT DB RUN SFX,...: pickle of a wave (common.load)"""
import sys,pickle
from common import *
O=load(sys.argv[2],int(sys.argv[3]),sys.argv[4].split(','))
pickle.dump(O,open(sys.argv[1],'wb'))
for s,P in O.items(): print(s,'stand',P['T'],'deaths',[(round(t,1),m) for t,m,_ in P.get('deaths',[])][:6],'wipe',P.get('wipe'),'done20',round(sum(x[3] for x in P['done'] if 0<=x[0]<20)/1e6),'done60',round(sum(x[3] for x in P['done'] if 0<=x[0]<60)/1e6))
