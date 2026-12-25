import sys; sys.path.insert(0,'/tmp/ob')
from d import *; from sum import casts
import pickle,statistics as st
L=pickle.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903nt-ridge/work/casts.pkl','rb'))[24460440]; Z=pickle.load(open('/tmp/ob/logev.pkl','rb'))
lx=sorted((q[0],q[2]) for q in L['casts'] if q[1]==821 and q[3]=='cast')
n=lambda x,s:len([1 for t,i in x if i==s and 15<=t<100])
ours=[]
for k in keys():
    tank=[g for g in k['M'] if k['M'][g][2]=='tank'][0]; h=[g for g in k['M'] if k['M'][g][2]=='healer'][0]; x=casts(k,tank,0,130)
    heal=(c.execute("select sum(effective) from heal_done where run_id=? and instance_id=? and guid=? and t between ? and ?",(k['run'],k['inst'],h,k['s']+20000,k['s']+80000)).fetchone()[0] or 0)/1e6
    ours.append((n(x,121253),n(x,115181),n(x,116705),min(t for t,s in x if s==1241059),heal,len([1 for t,s in casts(k,h,20,80) if s==19750])))
print('LOG KS,BoF,SHS',n(lx,121253),n(lx,115181),n(lx,116705),'first CI',round(min(t for t,s in lx if s==1241059),1),'healer effective 20-80 M',round(sum(z.get('amount',0) for z in Z['heal'] if z['sourceID']==820 and 20<=z['t']<80)/1e6,1))
print('ours median',[round(st.median(c),1) for c in zip(*ours)],'ranges',[(round(min(c),1),round(max(c),1)) for c in zip(*ours)])
