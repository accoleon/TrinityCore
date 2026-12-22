"""gcds.py: the logged Holy Paladin's casts by the party's lowest health at that moment (health from the last event carrying each member's hit points) and by what Holy Shock,
Judgment and the spenders had ready: which choice each global cooldown was."""
import sqlite3,json,collections as C,statistics as st
r=sqlite3.connect('/tmp/lt-ref.sqlite'); hp={}; out=[]; last={}
sp={1:'tank',2:'war',3:'sham',7:'rog',8:'pal'}
Q=r.execute("select t,kind,ab,name,who,tgt,spec,pet,js from ev where pet=0 and kind in('cast','heal','damage') order by t")
inf=0
for t,k,ab,nm,who,tg,spec,pet,j in Q:
    e=json.loads(j)
    if e.get('maxHitPoints'):
        u=e['sourceID'] if e.get('resourceActor')==1 else e.get('targetID')
        if u in sp: hp[u]=100*e['hitPoints']/e['maxHitPoints']
    if k=='cast' and who==8 and ab in(415091,85673,20473,275773,1241413,19750,82326):
        P=next((c['amount'] for c in e['classResources'] if c['type']==9),None)
        out.append((t,nm,min(hp.values()) if hp else 100,'54149' in e.get('buffs','').split('.') or None,P,str(tg)))
for n in('Holy Shock','Judgment','Shield of the Righteous','Word of Glory','Flash of Light','Holy Light','Hammer of Wrath'):
    v=[x[2] for x in out if x[1]==n]; q=st.quantiles(v,n=4); print(n,len(v),'lowest member at %.0f / %.0f / %.0f'%tuple(q))
# what follows each cast, and Holy Shock's gap to its own previous cast beside its recharge
hs=[x for x in out if x[1]=='Holy Shock']; prev=None
print('Holy Shock at enemy',sum(x[5].split('.')[0] not in('1','2','3','7','8') for x in hs),'at member',sum(x[5].split('.')[0] in('1','2','3','7','8') for x in hs))
print('Flash of Light with Infusion', C.Counter(x[3] for x in out if x[1]=='Flash of Light'),'before Holy Shock Infusion up',C.Counter(x[3] for x in hs))
# casts a minute in each band of the lowest member's health at the previous cast
import bisect
B=C.defaultdict(C.Counter); T=C.Counter()
for a,b in zip(out,out[1:]):
    k='>=97' if a[2]>=97 else '90-97' if a[2]>=90 else '75-90' if a[2]>=75 else '50-75' if a[2]>=50 else '<50'
    d=b[0]-a[0]; d=d/1000 if out[-1][0]>1e6 else d
    if d>4: T['idle '+k]+=d; continue
    T[k]+=d; B[k][b[1]]+=1
for k in('>=97','90-97','75-90','50-75','<50'): print(k,'seconds',round(T[k]),'pauses over 4 s',round(T['idle '+k]),{n:round(v*60/T[k],1) for n,v in B[k].most_common()})
