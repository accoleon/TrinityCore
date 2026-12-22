"""bycount.py RUN.. - party damage a second (M/s, four damaging specs) by creatures alive, before The Hoardmonger; share of the seconds"""
import sys; from lib import *
B=((1,1),(2,3),(4,5),(6,7),(8,9),(10,11),(12,14),(15,99))
def row(n,Gs):
    out=[]; T=sum(len(G['act']) for G in Gs); tot=0
    for a,b in B:
        v=[sum(G['D'][k][x] for k in ALL)/1e6 for G in Gs for x in G['act'] if a<=len(G['A'][x])<=b]; out.append(f'{st.mean(v):.2f} ({len(v)/T:.2f})' if v else '-'); tot+=sum(v)
    print(f'{n:10s} | '+' | '.join(out)+f' | all {tot/T:.2f}; damage a party {tot/len(Gs):.0f} M')
print('run | '+' | '.join(f'{a}-{b}' for a,b in B)); R=load('ref')['ref']; row('reference',[grid(R,R['end'])])
for n in sys.argv[1:]:
    P=load(n)
    for lv in(20,24): row(f'{n} +{lv}',[grid(p,p['end']) for p in P.values() if p['level']==lv])
