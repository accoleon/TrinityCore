import sys; sys.path.insert(0,'/tmp/ob')
from d import *; from sum import casts
import pickle
L=pickle.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903nt-ridge/work/casts.pkl','rb'))
S={'FoL':19750,'HL':82326,'WoG':85673,'LoD':85222,'SotR':415091,'HS':20473,'Judg':275773,'HoW':1241413,'Arm':(432459,432472)}
for run in (24460440,24953478):
    lk=L[run]; h=[i for i,p in lk['pl'].items() if p[1]=='healer'][0]
    print(run,'LOG',{n:sum(1 for x in lk['casts'] if x[1]==h and x[3]=='cast' and 20<=x[0]<80 and x[2] in (s if isinstance(s,tuple) else (s,))) for n,s in S.items()})
    for k in keys(str(run)):
        g=[g for g in k['M'] if k['M'][g][2]=='healer'][0]
        z=casts(k,g,20,80); print('   ',k['name'],{n:sum(1 for x in z if x[1] in (s if isinstance(s,tuple) else (s,))) for n,s in S.items()})
