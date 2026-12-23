import pickle,sys,collections as C
for k in('aa','ab','ac','ad','ba','bc'):
    P=pickle.load(open(f'pk/no/{k}.pkl','rb')); m=P['mem']; t0=next(e[0] for e in P['ev'] if (e[2],e[3])==('passage','result') and e[4]['means']=='conceal')
    unc=next((e[0] for e in P['ev'] if (e[2],e[3])==('passage','uncover')),None); print('=====',k,'passage',round(t0,1),'uncover',unc and round(unc-t0,2),next(e[4] for e in P['ev'] if (e[2],e[3])==('passage','result') and e[4]['means']=='conceal'))
    f={}
    for e in P['ev']:
        if t0-3<e[0]<t0+7 and (e[2],e[3])==('damage','done'):
            f.setdefault((e[4]['target'],e[4]['target_guid'][-4:]),{}).setdefault(m.get(e[1]),[round(e[0]-t0,2),e[4]['spell'],0]); f[(e[4]['target'],e[4]['target_guid'][-4:])][m.get(e[1])][2]+=e[4]['amount']//1000
    for c,v in f.items(): print('  ',*c,{a:tuple(b) for a,b in sorted(v.items(),key=lambda q:q[1][0])})
    for e in P['ev']:
        if t0-3<e[0]<t0+4 and e[2]=='rotation' and e[3] in('cast_verified','cast_unverified'): print('     cast',round(e[0]-t0-e[4].get('read_ms',300)/1000,2),m.get(e[1]),e[4]['spell'],e[4].get('target'),round(e[4].get('cast_distance') or 0))
