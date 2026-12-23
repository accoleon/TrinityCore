import sys,json,collections as C,statistics as S
sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__))); import rides2 as r2
D=r2.D; A=[]; per={}
combat={}
for run,R in D.items():
    o,T,cast,PL=r2.wins(run,R); per[run]=(o,T,cast,PL); A+=[r for r in o if not r['dash'] and not r['form'] and not r['during']]
def tankpos(run,t):
    o,T,cast,PL=per[run]; k=[a for a,p in PL.items() if p[1]=='tanks'][0]; v=T[k]
    b=min(v,key=lambda p:abs(p[0]-t)); return b if abs(b[0]-t)<4 else None
json.dump(A,open('/tmp/pv/rides.json','w'))
print('role | windows | median yd | median s | runs with one')
for role in('tanks','healers','dps'):
    x=[r for r in A if r['role']==role]; print(role,len(x),'%.0f'%S.median(r['yd'] for r in x),'%.1f'%S.median(r['t1']-r['t0'] for r in x),len({r['run'] for r in x}))
print('per run', {k:C.Counter(r['who'].split('-')[1]+'/'+r['role'][0] for r in A if r['run']==k) for k in ('26968381','22980036')})
for r in A:
    r['tk0']=tankpos(r['run'],r['t0']); 
x=[r for r in A if r['role']!='tanks' and r['tk0']]
d=[((r['tk0'][1]-r['p0'][0])**2+(r['tk0'][2]-r['p0'][1])**2)**.5 for r in x]
print('member to tank as the ride is seen first: quartiles',[round(q) for q in S.quantiles(d,n=4)],'n',len(d), '>=40 yd',sum(v>=40 for v in d))
print('level >=18:',len([r for r in A if r['lvl']>=18]),'windows in',len({r['run'] for r in A if r['lvl']>=18}),'runs of',len([1 for R in D.values() if R['level']>=18]), 'tank',[(r['run'],r['who'],round(r['t0'])) for r in A if r['lvl']>=18 and r['role']=='tanks'])
# where, as game coordinates, in 60 yd cells of the midpoint
print(C.Counter((round((r['p0'][1]+r['p1'][1])/2/60)*60,-round((r['p0'][0]+r['p1'][0])/2/60)*60) for r in A).most_common(40))
last=[r['t0']-r['last'] for r in A]; print('last own cast before the ride, quartiles',S.quantiles(last,n=4))
print('--deaths')
for run,R in D.items():
    o,T,cast,PL=per[run]
    for e in R['Deaths']:
        a=e['targetID']; t=(e['timestamp']-R['start'])/1000
        if a not in PL: continue
        near=[c for c in cast.items()]
        res=[(round((q['timestamp']-R['start'])/1000-t),q['abilityGameID']) for q in R['Casts'] if q['type']=='cast' and q.get('targetID')==a and q['abilityGameID'] in(20484,61999,20707,391054,95750,2006,2008,7328,50769,115178,361227,345130,212036,212048,212056,212040,212051,265116,385403) and (q['timestamp']-R['start'])/1000-t>0][:1]
        nx=[p for p in T[a] if p[0]>t+3][:1]; at=[p for p in T[a] if p[0]<=t+.5][-1:]
        fast=[(round(r['t0']-t),round(r['t1']-t),round(r['yd']),'%.1f'%r['v'],'dash' if r['dash'] else 'form' if r['form'] else 'cast' if r['during'] else 'ride') for r in o if r['a']==a and t<r['t0']<t+150]
        nc=[round(c-t) for c,_ in cast[a] if c>t+3][:1]
        gap=((nx[0][1]-at[0][1])**2+(nx[0][2]-at[0][2])**2)**.5 if nx and at else -1
        tk=tankpos(run,nx[0][0]) if nx else None
        # back with the tank: first time within 40 yd of it
        back=next((round(p[0]-t) for p in T[a] if nx and p[0]>=nx[0][0] and (q:=tankpos(run,p[0])) and ((q[1]-p[1])**2+(q[2]-p[2])**2)**.5<=40),None)
        print(run,'+%d'%R['level'],PL[a][0],'%.0f'%t,'res',res,'seen again +%s, %.0f yd off'%(round(nx[0][0]-t) if nx else None,gap),'first cast',nc,'beside tank',back,'fast',fast[:4])
