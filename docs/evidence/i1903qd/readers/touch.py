import sys,collections as C,pickle,statistics as S,json;sys.path.insert(0,'readers')
from mj import load
R=C.defaultdict(list);sets=C.Counter()
role=lambda s:'tank' if s in('Blood','Brewmaster','Guardian') else 'healer' if s in('Holy','Restoration') else 'dealer'
RR=C.defaultdict(list);rs=0
for r in pickle.load(open('../../i1903nu/logs.pkl','rb')):
    if r['run']=='27596246': continue
    bl=[x for x in r['spec'].values() if x=='Blood']
    sup=[e['t'] for e in r['bcast'] if e['abilityGameID']==1234233 and e['type']=='cast']
    for s in sup:
        if s+18>r['hi']-r['lo']: continue
        sets['log']+=1
        if r['run']=='26968381': rs+=1
        for e in r['debuff']:
            if e['abilityGameID']==1234846 and e['type'] in('applydebuff','applydebuffstack') and s<=e['t']<=s+20:
                R[('log',role(r['spec'][e['targetID']]))].append(e['t']-s)
                if r['run']=='26968381': RR[r['spec'][e['targetID']]].append(e['t']-s)
for d in('no','po'):
  for P in load('../../i1903qc/work/'+d):
    for nm,a,b,*_ in P['enc']:
        if 'Hoard' not in nm: continue
        sup=[]
        for e in P['ev']:
            if a<=e[0]<=b and e[2:4]==('damage','taken') and e[4]['spell']==1234734 and (not sup or e[0]-sup[-1]>12): sup.append(e[0]-1.4)
        died=[x[0] for x in P['ev'] if x[2:4]==('death','died') and a<=x[0]<=b+1]
        for s in sup:
            if s+18>b or any(x<s+18 for x in died): continue
            k=f"{d}{P['lv']}"; sets[k]+=1
            for e in P['ev']:
                if s<=e[0]<=s+20 and e[2:4]==('heal','x'): pass
                if s<=e[0]<=s+20 and e[2:4]==('encounter','soak') and e[4].get('spell')==1234740 and e[4].get('role') in('landed','touched','soaked'): R[(k,'soak')].append(1)
                if s<=e[0]<=s+20 and e[2:4]==('dispel','applied') and e[4]['aura']==1234846:
                    R[(k,role(P['mem'][e[1]])) if False else (k,role(next((v for g,v in P['mem'].items() if g==e[4]['target_guid']),'?')))].append(e[0]-s)
for k,v in sorted(R.items(),key=str): print(k,'per set %.2f'%(len(v)/sets[k[0]]),'within 6.5 s per set %.2f'%(sum(x<=6.5 for x in v)/sets[k[0]]),'med %.1f'%S.median(v),'first %.1f'%min(v))
print(sets); print('ref',{k:(round(len(v)/rs,2),round(sum(x<=6.5 for x in v)/rs,2)) for k,v in RR.items()})
P=next(load('../../i1903qc/work/po',['bb'])); a=[x[1] for x in P['enc'] if 'Hoard' in x[0]][0]
n=0
print(C.Counter((e[4].get('role'),e[4].get('state')) for e in P['ev'] if e[2:4]==('encounter','soak') and e[4].get('spell')==1234740))
for e in P['ev']:
    if a+190<=e[0]<=a+206 and e[3]=='soak' and '1234740' in json.dumps(e[4]): print(round(e[0]-a-190.7,2),P['mem'].get(e[1]),e[2],json.dumps(e[4])[:420])
print('--- histogram')
for k,v in sorted(R.items(),key=str):
    c=C.Counter(min(int(x),14) for x in v); print(k,{i:round(c[i]/sets[k[0]],2) for i in range(1,15)})
