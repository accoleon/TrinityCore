"""boon.py PKL..: Warding Incense: when the aura lands on the party and what the planner did"""
from common import *
for f in sys.argv[1:]:
    for n,P in pickle.load(open(f,'rb')).items():
        a=sorted(round(t,1) for t,m,s,w,st_,r in P['auras'] if s==1271545 and w=='apply')
        E=[(round(t,1),m[:4],d.get('result') or d.get('state') or k.split('.')[1],d.get('reason','') or d.get('at','')) for t,m,k,d in P['other'] if (k.startswith('boon.') or (k=='controller.order' and d.get('kind')=='boon')) and -25<t<40]
        print(f[:2],n,'aura',a[:1],len(a),E[:9])
