import pickle,sys
from dmg import pulls
for f in sys.argv[1:]:
    d=pickle.load(open(f,'rb')); s,e,xs=pulls(d)[0]
    print(d['name'],f'{e-s:.0f}s',' '.join(f"{t-s:.0f}:{p.get('window')}:{p.get('result')}:{p.get('pack')}:{p.get('at_tank')}/{p.get('most')}:h{p.get('health',p.get('health_pct','?'))}" for t,mm,ff,y,p in d['rows'] if y=='burst_window' and s+7.7<t<=e))
