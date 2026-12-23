"""the +21 log's gathers before The Hoardmonger against route blood's, projected with each recorded party's own first model at its first gather"""
from plib import *
import pickle
N=lib(None,'tree'); FO=pickle.load(open('w/F.pkl','rb')); dc=lambda r:r['tank']+r['oth']; CH=lambda d:1-math.exp(-d) if d<1e8 else 1.
P={'g3':[241813]*2,'g1':[241813]*2,'tender':[241814],'gatherer':[241813],'m4':[241808,241809,241809],'str':[241816],'spirit':[245855],
 'b2':[241813,241816],'b3':[241809,241809,241816,241816,241808],'b5':[241814,241813,241813],'b4':[241814,241813,241813],'b6':[241808]+[241809]*4,'b7':[245855,241813,241813,241814],
 'b8':[241808,241809,241809,241814,241813],'b9':[241808,241809,241809],'str3':[241816]*3,'b30':[245146],'b31':[245145,245190,245143,245143],'b24':[241874]*3,'b16':[241808,241809,241809],'b29':[241872,241872,241874,241874,241874],'b17':[241808,241809,241809,241874,241874],'b18':[241808,241809,241809],'b19':[241874]*3,'b20':[241874]*2,'b23':[241872,241872,241874,241874,241874]}
print('forces',{k:sum(FO.get(e,0) for e in v) for k,v in P.items()})
for lv in(20,24): print(lv,'health M',{k:round(sum(hp(e,lv) for e in v)/1e6) for k,v in P.items()})
G={'blood pulls 1,2,3,5':['g1','b2','b3','b5'],'the same with spirit, tender, striker':['g1','tender','b2','spirit','str','b3','b5'],'g1,tender,b2,str,b3':['g1','tender','b2','str','b3'],'g1,tender,b2,str,b3,b5':['g1','tender','b2','str','b3','b5'],'g1,tender,b2,spirit':['g1','tender','b2','spirit'],
 'spirit':['spirit'],'blood 6,7':['b6','b7'],'three strikers,6,7':['str3','b6','b7'],'three strikers,6':['str3','b6'],'7':['b7'],'16-20':['b16','b17','b18','b19','b20'],'17-20':['b17','b18','b19','b20'],'23,24':['b23','b24'],'23':['b23'],'29':['b29'],'30':['b30'],'31':['b31'],'30,31':['b30','b31']}
for g,c in G.items():
    out=[]
    for lv,ks in((20,('aa','ab','ac','ad')),(24,('ba','bb','bc','bd'))):
        x=[];kk=[];tk=[];mm=set()
        for s in ks:
            d=dict(F['DEC'][s][0][1]); d['party_heal']=max(d['party_heal'],.35*F['MH'][s,'Holy']); tg=[T(lv,e,0.,0.,None,i+1) for i,p in enumerate(c) for e in P[p]]
            r=project(N,s,d,tg,6+4*len(c),burst=d['burst_ready'] if len(c)>3 else 0.); x.append(CH(dc(r)));kk.append(r['kill']);tk.append(CH(r['tank']));mm.add(r['meets'])
        out.append(f"+{lv}: chance {min(x):.2f}-{max(x):.2f} (tank {S.median(tk):.2f}) kill {S.median(kk):.0f} s{' SPIKES' if True in mm else ''}")
    print(g,sum(FO.get(e,0) for p in c for e in P[p]),'forces',sum(len(P[p]) for p in c),'creatures |',' | '.join(out))
