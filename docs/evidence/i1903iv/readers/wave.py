"""wave.py: party run 7 beside the wave from the key to The Hoardmonger's pull, party by party: wave.py RUN [RUN]. The boss is pulled at the pre-pull's end.
Needs WORK/raw/wave.sqlite read by `streams.py wave` (pk/wave-RUN.pkl)."""
import budget as B, collections as C, json, statistics as st, sys
from division import offsec
def rows(db,run,pk,tag):
    B.DB,B.RUN,B.PK=db,run,pk; PS=B.load(); c=B.sqlite3.connect(f'file:{db}?mode=ro',uri=True); out=[]
    for P in PS:
        O=offsec(P,c); b2=P['B'][1]; b3=P['raw'][2] or next((t for t,g,k,p in P['E'] if k=='pull.prepull' and p.get('result')=='pull' and p.get('entry')==241812),None); P['B'][2]=int(b3 or P['n']); e=int(b3 or P['n']); v=[len(B.rng(P,i)) for i in range(3)]
        of=[s for s in O if s<e and P['cls'][s]=='fight']; of2=[s for s in of if s>=b2]; z=C.Counter(P['cls'][s] for s in range(e))
        U=[(t,p) for t,g,k,p in P['E'] if k=='gate.use' and p.get('result')=='used' and t<=e]; g=[t for t,p in U if p.get('spawn') in SP]
        dd=len([t for t,m,_ in P['f']['deaths'] if 0<=t<=e]); w=len([t for t in P['wipes'] if t<=e])
        r=dict(set=tag,s=P['s'].translate(FIRST) if tag=='3' else P['s'],lv=P['lv'],pulled=round(b3) if b3 else None,b=v,off=len(of),off2=len(of2),walk=z['offering walk']+z['offering stand'],stand=z['stand'],healer=z['healer'],n=len(g),last=round(max(g)) if g else None,deaths=dd,wipes=w,used=[f"{p.get('spawn')%1000}@{t:.0f}" for t,p in U if p.get('spawn') in SP],end=e)
        out.append(r); print(tag,r['s'],r['lv'],'| boss',r['pulled'],'| blocks',v,'| left-out',r['off'],'after pull 12',r['off2'],'| offering',r['walk'],'stand',r['stand'],'healer',r['healer'],'| deaths',dd,'wipes',w,'|',' '.join(r['used']))
    return out
# the second wave's characters took the guids of the first one's, and the archive names a guid once: xe is xa in run 3
FIRST=str.maketrans('efgh','abcd')
SP={11000478,11000480,11000498,11000453,11000479,11000469,11000458,11000492}
if __name__=='__main__':
    A=rows(B.W+'/run7.sqlite','5',B.W+'/pk/r7-5.pkl','run7'); W=[r for run in sys.argv[1:] for r in rows(B.W+'/raw/wave.sqlite',run,f'{B.W}/pk/wave-{run}.pkl',run)]
    for lv in(20,24):
        for t,S in[('run7',A)]+[(f'run {x}',[r for r in W if r['set']==x]) for x in sys.argv[1:]]+[('waves',W)]:
            G=[r for r in S if r['lv']==lv and r['pulled']]; m=lambda k: (round(st.median(k(r) for r in G)),min(k(r) for r in G),max(k(r) for r in G)) if G else None
            print(f'+{lv} {t}: {len(G)} pulled him of',len([r for r in S if r['lv']==lv]),'| at (median, least, most)',m(lambda r:r['pulled']),'| blocks',[m(lambda r:r['b'][i]) for i in range(3)],'| left-out',m(lambda r:r['off']),'after pull 12',m(lambda r:r['off2']),'| offering',m(lambda r:r['walk']),'| deaths',sum(r['deaths'] for r in S if r['lv']==lv),'wipes',sum(r['wipes'] for r in S if r['lv']==lv))
