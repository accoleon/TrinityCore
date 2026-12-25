import sys; sys.path.insert(0,'/tmp/ob')
from d import *; from sum import casts
for k in keys():
    tank=[g for g in k['M'] if k['M'][g][2]=='tank'][0]
    for e in ev(k,['defensive_order','defensive'],0,140,tank):
        if '115203' in json.dumps(e[5]) or 'Fortifying' in json.dumps(e[5]):
            p=e[5]; print(k['name'],round(e[0],1),e[3],json.dumps(p)[:900])
    for e in ev(k,None or ['relief','tank_relief','need'],0,140): print('  R',round(e[0],1),json.dumps(e[5])[:300])
