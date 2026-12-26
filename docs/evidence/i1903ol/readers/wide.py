import pickle,statistics as S
R=pickle.load(open('gathers.pkl','rb')); q=lambda v:[round(x,1) for x in S.quantiles(v,n=4)] if len(v)>1 else v
t=lambda g:bool(g['turn'] and g['turn']['back']>=8 and g['turn']['toward']<=75)
A=lambda G:[g['arr'] if g['arr'] is not None else 15.5 for g in G]
for lo in (10,15,20):
    W=[g for g in R if g['n']>=8 and max(x for x in(g['gap4'],g['gap0'],g['turn'] and g['turn']['gap'],0) if x is not None)>=lo]
    for nm,G in(('turned back',[g for g in W if t(g)]),('no turn',[g for g in W if not t(g)])):
        cl=[g for g in G if g['gap0'] is not None and g['gap4'] is not None]
        print(f'packs of 8+, median gap {lo}+ yd in the last seconds:',nm,len(G),'0.8 near after stop',q(A(G)),'by 4 s',sum(x<=4 for x in A(G)),'gap at stop',q([g['gap0'] for g in cl]),'slow at the end',sum(g['v2']<.7*g['v4'] for g in G),'closed before the stop (gap at stop<=.6 gap 4 s before)',sum(g['gap0']<=.6*g['gap4'] for g in cl),'control',sum(bool(g['ctrl']) for g in G))
print('by tank spec'); 
for s in sorted({g['spec'] for g in R}):
    G=[g for g in R if g['spec']==s and g['n']>=8]; print(' ',s,len(G),'turned',sum(map(t,G)),'arrive',q(A(G)))
