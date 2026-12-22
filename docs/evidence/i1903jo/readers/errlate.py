"""errlate.py PKL..: errand orders by member against second 0 of the Spirit's stand: accepted, ended, the member's yards from the tank at 0, its first strike on the Spirit and the damage 0..5 s"""
import sys; sys.path.insert(0,'rd')
from common import *
from sec import pos,near
for f in sys.argv[1:]:
    for n,P in pickle.load(open(f,'rb')).items():
        dp=pos(P)
        for t,m,k,d in P['other']:
            if k=='controller.order' and d.get('errand') and d['state']=='accepted':
                e=next((x for x in P['other'] if x[1]==m and x[2]==k and x[3].get('order_id')==d.get('order_id') and x[0]>t and x[3]['state'] in('landed','missed','cancelled','refused')),None)
                a,b=near(dp[m],0),near(dp['tank'],0)
                y=((a[1]-b[1])**2+(a[2]-b[2])**2)**.5 if a and b else -1
                fs=min((x[0] for x in P['done'] if x[1]==m and x[4]==SPIRIT and x[3]>30000 and x[0]>-15),default=None)
                print(f[:2],n,m,'accepted',round(t,1),d.get('target_entry'),'ended',(round(e[0],1),e[3]['state'],e[3].get('reason')) if e else None,'yd from the tank at 0:',round(y),'first Spirit strike',fs and round(fs,1))
