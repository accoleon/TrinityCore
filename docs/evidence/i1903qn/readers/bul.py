import sys,json; sys.path.insert(0,'r'); import mj,collections as C
for s in ("qf","no","po"):
  for P in mj.load("h/"+s):
    if P['lv']!=24: continue
    hl=next(g for g in P['mem'] if P['mem'][g]=="Holy")
    for e in P['enc']:
        if e[0]!="The Hoardmonger" : continue
        o=[]; thr=[]
        for x in P['ev']:
            t=x[0]-e[1]
            if not -10<t<e[2]-e[1]: continue
            if x[1]==hl and x[4].get('spell') in (432459,432472) and (x[2],x[3])in(('rotation','cast'),): o.append(f"{t:.0f}{'B' if x[4]['spell']==432459 else 'S'}:{str(x[4].get('target') or x[4].get('what'))[:6]}")
            if (x[2],x[3])==('damage','taken') and x[4].get('spell')==1234734 and (not thr or t-thr[-1]>12): thr.append(t)
        ab=C.Counter()
        for x in P['ev']:
            if e[1]<=x[0]<=e[2] and (x[2],x[3])==('damage','taken') and x[4].get('absorbed'):
                sh=x[4].get('absorbs') or x[4].get('absorb_by') or x[4].get('shields')
                ab[P['mem'][x[1]][:4]]+=x[4]['absorbed']
        print(s,P['s'],e[3],"| arms",*o,"| throws",*[f"{t:.0f}" for t in thr],"| abs k/s",{k:round(v/(e[2]-e[1])/1e3,1) for k,v in ab.items()})
P=next(mj.load('qf',['ba']))
print([json.dumps(x[4]) for x in P['ev'] if '432607' in str(x[4])][:2])
print([json.dumps(x[4])[:500] for x in P['ev'] if x[4].get('spell')==432459][:4])
