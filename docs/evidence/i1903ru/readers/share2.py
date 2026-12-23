"""Damage (with absorbs) on the tank a creature-second, draw over stand, by the creatures of the gather alone; gathers with no earlier creature alive; seconds since each creature's contact"""
import pickle,math,json,sqlite3,statistics as S
from collections import defaultdict
G=[g for g in pickle.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903rp/gathers.pkl','rb')) if g['stand'] and g['stand']-g['contact']>=5]
c=sqlite3.connect('file:'+__import__('os').environ['EVENTS']+'?mode=ro',uri=True)
tk={r[1][-2:]:r[0] for r in c.execute("select guid,name from bot where name like 'Kedrel%'")}
import glob
logs={}
for f in glob.glob('/home/accoleon/wowmidnight-runtime/evidence/i1903rp/log-*.pkl'):
    r=pickle.load(open(f,'rb')); a=r['a']; t0=[k for k,v in r['spec'].items() if v=='Blood'][0]
    logs[r['code']]=[((e['timestamp']-a)/1000,(e['sourceID'],e.get('sourceInstance',0)),e.get('amount',0)+(e.get('absorbed',0) or 0),e['abilityGameID']) for e in r['ev']['DamageTaken'] if e.get('targetID')==t0 and e['type']=='damage' and 'sourceID' in e]
dead={}
for g in G:
    if g['side']=='logs': g['T']=[x for x in logs[g['id']] if x[1] in g['first'] and g['contact']-1<=x[0]<=g['stand']+15]; g['dead']=g['dead']
    else:
        g['T']=[];
        for t,p in c.execute("select t,payload from event where run_id=2 and guid=? and t between ? and ? and feature='damage' and type='taken'",(tk[g['id']],int(g['contact']*1000-1000),int(g['stand']*1000+15000))):
            d=json.loads(p)
            if d.get('source_guid') in g['first']: g['T'].append((t/1000,d['source_guid'],d.get('damage',0)+d.get('absorbed',0),d.get('spell') or 1))
        dd={}
        for b in [r[0] for r in c.execute("select guid from bot where name like ?",('%'+g['id'],))]:
            for t,p in c.execute("select t,payload from event where run_id=2 and guid=? and t between ? and ? and feature='damage' and type='done' and payload like '%\"killed\":true%'",(b,int(g['contact']*1000),int(g['stand']*1000+15000))): dd[json.loads(p)['target_guid']]=t/1000
        g['dead']=dd
def life(g,k,a,b): return max(0,min(b,g['dead'].get(k,1e18))-max(a,g['first'][k]))
pickle.dump(G,open('/home/accoleon/wowmidnight-runtime/evidence/i1903ru/gathers-blows.pkl','wb'))
for side,lv in(('logs',None),('ours',None),('ours',20),('ours',24)):
    L=[g for g in G if g['side']==side and (lv is None or g['lv']==lv)]
    D=C=E=F=0;r=[]; age=defaultdict(float);an=defaultdict(float); mel=defaultdict(float)
    for g in L:
        a,b=g['contact'],g['stand']
        d=sum(x[2] for x in g['T'] if a<=x[0]<b); e=sum(x[2] for x in g['T'] if b<=x[0]<b+10)
        cc=sum(life(g,k,a,b) for k in g['first']); f=sum(life(g,k,b,b+10) for k in g['first'])
        D+=d;C+=cc;E+=e;F+=f
        if e and cc>5: r.append((d/cc)/(e/f))
        for x in g['T']:
            if a<=x[0]<b: age[min(12,int(x[0]-g['first'][x[1]])//2*2)]+=x[2]
        for k in g['first']:
            for s in range(0,40,2): an[min(12,s)]+=life(g,k,max(a,g['first'][k]+s),min(b,g['first'][k]+s+2))
    r.sort()
    print(side,lv,len(L),'k a creature-s draw %.1f stand %.1f share %.2f (median %.2f, p25 %.2f p75 %.2f)'%(D/C/1e3,E/F/1e3,D/C/(E/F),S.median(r),r[len(r)//4],r[3*len(r)//4]),'by s since contact',{k:round(age[k]/an[k]/1e3/(E/F/1e3),2) for k in sorted(an) if an[k]>20})
