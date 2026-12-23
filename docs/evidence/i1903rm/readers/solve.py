from cmp import *
import re,statistics as S
PO=pickle.load(open('pool.pkl','rb'))
for r in ROWS:
    if r['lv']!=24 or not r['d']['route_pulls'].startswith(('16','18')) or r['cut']<4: continue
    m=model_targets(r); d=r['d']
    if not m or not m[1] or d['patrols']: continue
    raw=sum(x[2] for x in m[0]); t=re.search(r':t:(\d+)k',d['members'])
    if not t: continue
    f=float(t[1])*1e3/(raw*d['tank_reach']); 
    pool=d['tank_reach_slope']*d['tank_raw']*raw/(f-.45) if .46<f<1.24 else None
    print(r['s']+r['k'],round(r['t']),d['route_pulls'],'beside',r['beside'],'raw %.0fk factor %.2f'%(raw/1e3,f),'maximum the server used',pool and '%.2fM'%(pool/1e6),'seen at the choice',PO[r['s'],r['k'],round(r['t'],2)]['Blood'],'chance',round(r['chance'],2),'died',len(r['died']))
