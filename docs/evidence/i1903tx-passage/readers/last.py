"""last.py PKL...: how the causeway ends: the last three creatures by death, the seconds the last lives alone, the party's damage a second in the first 40 s and from there on, and the living creatures' health at +40 s."""
import pickle,sys,statistics as st
from pathlib import Path; sys.path.insert(0,str(Path(__file__).resolve().parents[2]/'i1903tn-causeway'/'readers'))
from cw import pack,hpat
R=[]
for f in sys.argv[1:]:
    d=pickle.load(open(f,'rb')); p=pack(d)
    if not p: continue
    cr,s,W=p; o=sorted(cr,key=lambda q:q[1]['dead'] or q[1]['last']); e=[(x['dead'] or x['last'])-s for _,x in o]; ids={k for k,_ in cr}
    r=[q for q in d['done'] if s<=q[0]<=s+e[-1] and tuple(q[5]) in ids]; a=sum(q[4] for q in r if q[0]<s+40)/40e6; b=sum(q[4] for q in r if q[0]>=s+40)/max(1,e[-1]-40)/1e6
    left=[(x['name'].split()[-1][:9],round(hpat(d,k,x,s+40))) for k,x in o if (x['dead'] or x['last'])>s+40]
    R.append((e[-1],e[-1]-e[-2],a,b,o[-1][1]['name'])); print(f.split('/')[-1][:-4],f'{e[-1]:.0f} s | last',[(x['name'].split()[-1],round(t)) for (_,x),t in zip(o[-3:],e[-3:])],f'| M/s first 40 s {a:.2f}, then {b:.2f} | at +40',left)
print('median end %.1f, last alone %.1f, M/s %.2f then %.2f'%tuple(st.median(x[i] for x in R) for i in range(4)))
