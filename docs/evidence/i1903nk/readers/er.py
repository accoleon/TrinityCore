"""er.py: The Blood is Life: the eruption over what the beast and its owner dealt while it lived; log | ours (DB dirs)."""
import pickle,sqlite3,json,sys,collections as C,statistics as st
L=pickle.load(open('log.pkl','rb')); A=L['A']; own=L['own']; ab=L['ab']; q=lambda v:[round(sorted(v)[int(len(v)*x)],2) for x in(.1,.3,.5,.7,.9)] if v else None
SH=None
D=[(e['t'],('own' if e['sourceID']==1 else {217228:'beast',27893:'drw',26125:'ghoul'}.get(A.get(e['sourceID'],{}).get('gameID'),'?')),e['abilityGameID'],e.get('amount',0)+e.get('absorbed',0),e.get('hitType')==2) for e in L['DamageDone'] if e['type']=='damage' and (e['sourceID']==1 or own.get(e['sourceID'])==1)]
heal=[(e['t'],e['amount']+e.get('overheal',0),e.get('overheal',0)) for e in L['Healing'] if e['abilityGameID']==434273 and e['type']=='heal']; print('log heals',len(heal),[(round(a),b) for a,b,c in heal][:20])
SHADOW={433895,434144,55078,460501,434246,1310571,50842,52212,49998}
def run(D,n,heal=()):
    e=[x for x in D if x[2]==434246]; g=[]
    for x in e:
        if g and x[0]-g[-1][-1][0]<.5: g[-1].append(x)
        else: g.append([x])
    out=[]
    for i in g:
        t=i[0][0]; w=[x for x in D if t-10.3<=x[0]<t-.0 and x[2]!=434246]; b=sum(x[3] for x in w if x[1]=='beast'); o=sum(x[3] for x in w if x[1]=='own'); pl=sum(x[3] for x in w if x[1]=='own' and x[2] in(433895,434144,55078,1310571,434246,195292,52212)); dr=sum(x[3] for x in w if x[1]=='drw')
        per=st.median(x[3]/(2 if x[4] else 1) for x in i); h=[y[1] for y in heal if abs(y[0]-t)<.5]
        out.append((round(t),len(i),round(per),sum(x[4] for x in i),round(b),round(o),round(pl),round(per/max(1,b),3),round(per/(b+pl),3),round(per/(b+o),3),h))
    print(n,len(out),'per/beast',q([x[7] for x in out]),'per/(beast+shadow)',q([x[8] for x in out]),'per/(beast+own)',q([x[9] for x in out]),'per',q([x[2] for x in out]),'targets',q([x[1] for x in out])); return out
for x in run(D,'log',heal): print('  ',x)
for d in ('dum','mj','nb'):
    c=sqlite3.connect(f'file:{d}/e.sqlite?mode=ro',uri=True); al=[]
    for g,n in c.execute("select guid,name from bot where name like 'Kedre%'").fetchall():
        X=[(t/1000,{None:'own',217228:'beast',27893:'drw',26125:'ghoul'}.get(p.get('source_entry'),'?'),p['spell'],p['amount'],p['crit']) for t,p in ((t,json.loads(p)) for t,p in c.execute("select t,payload from event where guid=? and feature='damage' and type='done' order by t",(g,)))]
        r=run(X,d+' '+n)
        if d=='dum':
            for y in r[:4]: print('  ',y)
