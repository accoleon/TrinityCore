"""orders.py PKL SFX..: group cooldown orders and Feast casts per party"""
import sys; sys.path.insert(0,'rd')
from common import *
P=pickle.load(open(sys.argv[1],'rb'))
for n in sys.argv[2:] or P:
    x=P[n]; o=[]
    for t,m,k,d in x['other']:
        if k=='controller.order' and d['kind']=='group_cooldown' and -15<t<66 and d['state'] in('issued','fired','refused','expired','cancelled'): o.append((round(t,1),m[:3]+' '+d['spell_name']+' '+d['state']+' '+d['reason']+(' STRIKE' if d.get('driver_spell') else '')))
    for t,y,ce,cg,s,d in x['enemy']:
        if ce==245855 and s==1238687 and -5<t<66: o.append((round(t,1),'FEAST '+y[11:]))
    print('==',n); [print('  ',*v) for v in sorted(o)]
