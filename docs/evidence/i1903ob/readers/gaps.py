import sys; sys.path.insert(0,'/tmp/ob')
from d import *; from sum import casts
import statistics as st
# every Keg Smash gap over 10 s inside the stand: Celestial Infusion in it, its absorb/draw auras, orders waiting, Tiger Palms at 65+ Energy
n=0;hit=0
for k in keys():
    tank=[g for g in k['M'] if k['M'][g][2]=='tank'][0]; x=casts(k,tank,10,130); ks=[t for t,s in x if s==121253]
    allci=[round(e[0],1) for e in ev(k,['order'],0,130,tank) if e[5].get('spell')==1241059 and e[5]['state']=='fired']
    ci=sorted(set([round(t,1) for t,s in x if s==1241059]+allci))
    for a,b in zip(ks,ks[1:]):
        if b-a<=10 or a<45: continue
        n+=1; c_=[t for t in ci if a<t<=b]; hit+=bool(c_)
        au=[(round((t-k['s'])/1000,1),sp,w) for t,sp,w in c.execute("select t,spell,what from member_aura where run_id=? and guid=? and spell in(1241059,450711,1265307) and t between ? and ? order by t",(k['run'],tank,k['s']+int(a*1000)-9000,k['s']+int(b*1000)))]
        od=[(round(e[0],1),e[5]['state'],e[5].get('reason')) for e in ev(k,['order'],a-40,b,tank) if e[5].get('spell')==1241059 and e[5].get('kind')=='guard']
        print(k['name'],'gap %.1f-%.1f (%.1f)'%(a,b,b-a),'CI',c_,'KS after CI %s'%(round(b-c_[-1],1) if c_ else '-'),'TP',len([1 for t,s in x if s==100780 and a<t<b]),'auras',au[:8],'guard',od[-4:])
print('gaps over 10 s in the stand',n,'with a Celestial Infusion before the next Keg Smash',hit)
