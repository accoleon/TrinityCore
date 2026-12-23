"""refus.py [v]: the state after each `Group.pull` leftover row (what keeps the next pull from the fight), seconds a key on trash at +20."""
import sys,pickle,json,collections as C,re
sys.path.insert(0,'/tmp/qt/docs/evidence/i1903qf/readers'); import mj
L=pickle.load(open('w/lite.pkl','rb')); SEC=['H','Hoard','S','Sent','N','Nal']
T=C.Counter(); LOW=C.Counter(); N=C.Counter(); bys=C.defaultdict(C.Counter); segs=[]
for P in mj.load('w/p'):
    if P['lv']!=20: continue
    s=L['qf'+P['s']]; b=s['boss']; cut=[0,b[0][0],b[0][1],b[1][0],b[1][1],b[2][0],s['n']]
    cur=(None,0,None); 
    rows=[(e[0],e[4]) for e in P['ev'] if e[2]=='pull' and e[3]=='leftover']+[(s['n'],{'result':'END'})]
    st=None
    for (t,d),(t2,_) in zip(rows,rows[1:]):
        r=d['result']; w=d.get('why') or ''
        k=r if r!='refused' and r!='not_asked' else r[:3]+':'+w
        N[k]+=1
        for i in range(int(t),int(t2)):
            sec=next(j for j in range(6) if i<cut[j+1] or j==5)
            if sec%2: continue
            T[k]+=1; a=s['alive'].get(i,0) if i<s['n'] else 0
            if a<=5: LOW[k]+=1
            bys[sec][k]+=1 if a<=5 else 0
        if t2-t>=8: segs.append((P['s'],round(t),round(t2-t),k,d.get('proj_kill_s'),d.get('proj_survival_s'),d.get('creatures'),d.get('beside')))
print('state after the row: rows, seconds a key on trash, of them with 5 or fewer alive (H,S,N)')
for k,v in T.most_common(45): print(f"{k:45} {N[k]:4} {v/4:6.1f} {LOW[k]/4:6.1f}   "+' '.join(f"{bys[x][k]/4:5.1f}" for x in (0,2,4)))
if len(sys.argv)>1:
    for x in segs: print(x)
