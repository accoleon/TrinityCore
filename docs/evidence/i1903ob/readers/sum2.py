import sys; sys.path.insert(0,'/tmp/ob')
from d import *; from sum import casts
import statistics as st
R=sys.argv[2] if len(sys.argv)>2 else '24460440'
for k in keys(R):
    tank=[g for g in k['M'] if k['M'][g][2]=='tank'][0]; x=casts(k,tank,0,130)
    ks=[q[0] for q in x if q[1]==121253]; f=lambda s:[round(q[0]) for q in x if q[1]==s]
    if R=='24460440': print(k['name'],'KS',len([1 for t in ks if 15<=t<100]),'BoF',len([1 for t in f(115181) if 15<=t<100]),'SHS',f(116705),'CI',f(1241059),'NIU',f(132578),'FORT',f(115203))
    print('  ',k['name'],'deaths',[(round(e[0],1),k['M'][e[1]][0][:-2],k['M'][e[1]][2][:4]) for e in ev(k,['death','died'],0,200) if e[1] in k['M']])
    print('   chain',[(round(e[0],1),e[5].get('result'),e[5].get('why') or e[5].get('name') or '') for e in ev(k,['chain'],0,200) if e[5].get('result') in('draw','stand','gathered','stop','fetch','fetch_end','stand_short','collapse','closed','done','kill')])
