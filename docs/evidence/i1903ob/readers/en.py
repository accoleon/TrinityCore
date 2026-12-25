import sys; sys.path.insert(0,'/tmp/ob')
from d import *; from sum import casts
import pickle
L=pickle.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903nt-ridge/work/casts.pkl','rb'))[24460440]
lx=sorted((q[0],q[2]) for q in L['casts'] if q[1]==821 and q[3]=='cast')
def f(x,a,b): return {n:len([1 for t,s in x if s==i and a<=t<b]) for n,i in (('KS',121253),('TP',100780),('BoK',205523),('BoF',115181),('ChiB',123986),('EH',322101),('PB',119582),('BOB',115399),('Para',115078),('CI',1241059),('SHS',116705))}
for a,b in((15,50),(50,100)):
    print('LOG',a,b,f(lx,a,b))
    for k in keys():
        tank=[g for g in k['M'] if k['M'][g][2]=='tank'][0]; print(' ',k['name'],f(casts(k,tank,a,b),a,b))
for k in keys()[:3]:
    tank=[g for g in k['M'] if k['M'][g][2]=='tank'][0]
    print(k['name'],' '.join('%.1f:%s'%(t,{121253:'KS',100780:'TP',205523:'BoK',115181:'BoF',123986:'CB',322101:'EH',119582:'pb',1241059:'CI'}.get(s,s)) for t,s in casts(k,tank,55,85)))
print('LOG',' '.join('%.1f:%s'%(t,{121253:'KS',100780:'TP',205523:'BoK',115181:'BoF',123986:'CB',322101:'EH',119582:'pb',1241059:'CI'}.get(s,s)) for t,s in lx if 55<=t<85))
