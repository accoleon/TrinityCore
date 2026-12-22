"""base.py RUN: runs 7 and 8 from pull 17's end to the Sentinel's pull: seconds of pulls 18-20, of 20 to him, of 16-20; deaths and wipes in each"""
import sys, budget as B
run=sys.argv[1]; d={'7':('run7','5','r7-5'),'8':('run8','6','r8-6'),'w':('ixa','4','ixa-4'),'x':('ixb','5','ixb-5')}[run]
B.DB,B.RUN,B.PK=f'{B.W}/{d[0]}.sqlite',d[1],f'{B.W}/pk/{d[2]}.pkl'
for P in B.load():
    b=P['B']; k=P['raw'][3]
    if not k:
        # staged where he died: the stretch starts with the key
        if d[0] not in('ixa','ixb') or not P['raw'][4]: print(P['s'],P['lv'],'no kill'); continue
        k=0
    c=lambda x,y,v:sum(x<=t<y for t in v)
    D=[r[0] for r in P['f']['deaths']]; W=[]
    for t,_ in P['f']['wipes']:
        if not W or t-W[-1]>30: W.append(t)
    print(P['s'],P['lv'],f"Hoardmonger dead {k:.0f} | 16-17 {b[4]-b[3]:.0f} s | 18-20 {b[5]-b[4]:.0f} s, deaths {c(b[4],b[5],D)} wipes {c(b[4],b[5],W)} | 20 to him {b[6]-b[5]:.0f} s, deaths {c(b[5],b[6],D)} wipes {c(b[5],b[6],W)} | dead to pull {b[6]-k:.0f} s, reached {bool(P['raw'][6])}")
