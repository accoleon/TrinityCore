exec(open('ref20.py').read().split("A=float")[0])
import pickle,statistics as st
A,B=1301.3,1397.6
NM={12294:'Mortal Strike',50622:'Bladestorm',260798:'Execute',1269383:'Heroic Strike',7384:'Overpower',446005:'Reap the Storm',445579:"Slayer's Strike",262115:'Deep Wounds',388539:'Rend',845:'Cleave',1:'swing',1464:'Slam',1306624:'1306624'}
ref=C.defaultdict(list); R20=C.defaultdict(list)
for e in r.events('DamageDone','Friendlies',A,B):
    if e.get('sourceID')!=4 or e['type']!='damage' or e['targetID']!=60: continue
    t=r.fs(e['timestamp'])-A; k=e['abilityGameID']; x=(e.get('hitType')==2,e['amount']+e.get('absorbed',0)); ref[k].append(x)
    if t<=20: R20[k].append(x)
F=[(f,p) for f,ps in(('kd3',('rb','rc','ra')),('kd4',('sa','sc')),('kd5',('ta','td'))) for p in ps]
our=C.defaultdict(list); O20=C.defaultdict(list); L=0
for f,p in F:
    v=pickle.load(open(f+'.c.pkl','rb'))[p]; L+=v['b']-v['a']
    rows=[x for x in v['rows'] if x[1]=='Tret']
    av=[x[0]-(x[4].get('read_ms') or 0)/1000 for x in rows if x[3]=='cast_verified' and x[4]['spell']==107574]
    gc=sorted(x[0]-(x[4].get('read_ms') or 0)/1000 for x in rows if x[3]=='cast_verified' and x[4]['spell'] in(12294,281000,7384,845,1269383,1464,167105,446035,260708,202168))
    g=[(round(a,1),round(b-a-(4.4 if a in [] else 0),1)) for a,b in zip(gc,gc[1:]) if 0<=a<20 and b-a>1.6]
    print(p,'presses in 20 s',sum(0<=x<20 for x in gc),'gaps over 1.6 s',g,'Avatar',[round(x,1) for x in av])
    for t,m,ft,ty,d,x,y in rows:
        if ft=='damage' and ty=='done' and d.get('amount') and d.get('target_entry')==244889 and t>=0:
            k=d.get('spell') or 1; z=(bool(d.get('crit')),d['amount']); our[k].append(z)
            if t<=20: O20[k].append(z)
def s(z): 
    c=[v for q,v in z if q]; n=[v for q,v in z if not q]
    return f"{len(c)/max(1,len(z)):.2f} crit, plain {st.mean(n)/1e3 if n else 0:4.0f}k, crit {st.mean(c)/1e3 if c else 0:4.0f}k"
print('on her only, first 20 s: ref',round(sum(v for z in R20.values() for q,v in z)/1e6,2),'ours',round(sum(v for z in O20.values() for q,v in z)/7e6,2))
for k in sorted(ref,key=lambda k:-sum(v for q,v in ref[k]))[:16]:
    print(k,NM.get(k,''),f"| fight/min ref {len(ref[k])/(B-A)*60:.1f} [{s(ref[k])}] ours {len(our[k])/L*60:.1f} [{s(our[k])}] || 20 s ref {len(R20[k])} [{s(R20[k])}] ours {len(O20[k])/7:.1f} [{s(O20[k])}]")
