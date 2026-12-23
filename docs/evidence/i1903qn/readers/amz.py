import sys,json; sys.path.insert(0,'r'); import mj
for s in ("qf","no","po"):
  for P in mj.load("h/"+s):
    m=P['mem']
    for e in P['enc']:
        casts=[x for x in P['ev'] if e[1]<=x[0]<=e[2] and (x[2],x[3])==('controller','order') and x[4].get('spell')==51052 and x[4].get('state') in ('fired','landed')]
        last=0
        for c in casts:
            if c[0]-last<5: continue
            last=c[0]
            h=[(m[x[1]][:1],round(x[0]-c[0],1),x[4]['spell']-1230000,'AMZ' if '145629' in str(x[4].get('taken_auras')) else '-') for x in P['ev'] if c[0]-1<=x[0]<=c[0]+9 and x[1] in m and (x[2],x[3])==('damage','taken') and x[4].get('spell') in(1234734,1234681,1235125,1234846) and x[4].get('kind')!='periodic']
            au=[(m[x[1]][:1],round(x[0]-c[0],1),x[4].get('what')) for x in P['ev'] if c[0]-1<=x[0]<=c[0]+9 and x[1] in m and x[3]=='aura' and x[4].get('spell')==145629]
            print(s,P['lv'],P['s'],"+%.0f"%(c[0]-e[1]),h,au[:12])
P=next(mj.load("h/qf",['ba']))
import collections
print(collections.Counter((x[2],x[3],x[4].get('state') or x[4].get('what'),x[4].get('reason'),x[4].get('spell')) for x in P['ev'] if x[4].get('spell') in(51052,145629)))
