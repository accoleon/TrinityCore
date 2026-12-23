import sys,json; sys.path.insert(0,'r'); import mj,collections as C
R=json.load(open('ref.json')); T=max(r[0] for r in R['casts'])
lg=C.Counter(r[2] for r in R['casts'] if r[1]=="Holy")
P=next(mj.load('qf',['ba'])); hl=next(g for g in P['mem'] if P['mem'][g]=="Holy"); TT=P['ev'][-1][0]
us=C.Counter(x[4]['spell'] for x in P['ev'] if x[1]==hl and (x[2],x[3])==('rotation','cast_verified'))
for k in sorted(set(lg)|set(us),key=lambda k:-lg[k]): print(k,"log %.2f ours %.2f"%(lg[k]/T*60,us[k]/TT*60))
