import sys,collections as C,statistics as S,json;sys.path.insert(0,'readers')
from mj import load
def q(v): v=sorted(v); return 'n%d min %.3g med %.3g max %.3g'%(len(v),v[0],S.median(v),v[-1]) if v else '-'
first=set()
for d in('po','no'):
  for P in load('../../i1903qc/work/'+d):
    m=P['mem']; ev=P['ev']
    for nm,a,b,res,h,i in P['enc']:
        if 'Hoard' not in nm: continue
        E=[e for e in ev if a-1<=e[0]<=(b or a)+3]
        th=[e for e in E if (e[2],e[3])==('damage','taken') and e[4]['spell']==1234734]
        tk=[e for e in E if (e[2],e[3])==('damage','taken') and e[4]['spell']==1234846]
        pb=[e for e in E if (e[2],e[3])==('damage','taken') and e[4]['spell']==1245593]
        dis=[(round(e[0]-a,1),m.get(e[1]),e[4].get('spell'),e[4].get('removed') ) for e in E if e[2]=='dispel' and '1234846' in json.dumps(e[4]) and e[3]=='applied']
        n=C.Counter(m[e[1]] for e in th)
        # sets: gaps
        ts=sorted(e[0] for e in th); sets=[]
        for t in ts:
            if not sets or t-sets[-1][0]>12: sets.append([t])
            sets[-1].append(t)
        print('##',d,P['s'],P['lv'],'enc',i,'%.0f-%.0f'%(a,b or 0),res,h and round(h),'throws',len(th),[len(s)-1 for s in sets],dict(n),'orig',q([e[4]['original'] for e in th]),'dmg/max',q([(e[4]['damage']+e[4]['absorbed'])/e[4]['max_hp'] for e in th]))
        print('    spores ticks',len(tk),dict(C.Counter(m[e[1]] for e in tk)),'orig',q([e[4]['original'] for e in tk]),'putrid',len(pb),'outc',C.Counter(e[4]['outcome'] for e in th),'KB',C.Counter((e[4]['spell'],m[e[1]]) for e in E if e[3]=='taken' and e[4].get('killed')))
        print('    dispel',dis)
        for e in E:
            k=(e[2],e[3])
            if k in first: continue
            if '1234740' in json.dumps(e[4]) or '1234846' in json.dumps(e[4]) or '1234734' in json.dumps(e[4]): first.add(k); print('       ROW',k,json.dumps(e[4])[:700])
