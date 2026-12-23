import pickle,collections as C,statistics as S
L=pickle.load(open('../../i1903nu/logs.pkl','rb'))
def q(v): v=sorted(v); return 'n%d min %.3g med %.3g max %.3g'%(len(v),v[0],S.median(v),v[-1]) if v else '-'
U=C.defaultdict(list);SU=[];spst=C.Counter()
for r in L:
    sp=r['spec']
    sup=[e['t'] for e in r['bcast'] if e['abilityGameID']==1234233 and e['type']=='cast']
    th=[e for e in r['taken'] if e['abilityGameID']==1234734 and e['type']=='damage' and e['targetID'] in sp]
    tk=[e for e in r['taken'] if e['abilityGameID']==1234846 and e['type']=='damage' and e['targetID'] in sp]
    db=[e for e in r['debuff'] if e['abilityGameID']==1234846]
    di=[(round(e['t'],1),sp.get(e['sourceID']),sp.get(e['targetID']),e['abilityGameID'],e['extraAbilityGameID']) for e in r['dispel'] if e.get('extraAbilityGameID')==1234846]
    print('##',r['run'],'sets',len(sup),'throws',len(th),C.Counter(sp[e['targetID']] for e in th),'unmit',q([e.get('unmitigatedAmount',0) for e in th if e.get('unmitigatedAmount')]))
    print('  spores ticks',len(tk),'unmit',q([e.get('unmitigatedAmount',0) for e in tk if e.get('unmitigatedAmount')]),'applies',C.Counter((e['type']) for e in db),C.Counter(sp.get(e['targetID']) for e in db if e['type'] in('applydebuff','applydebuffstack')),'dispels',di)
    pb=[e for e in r['taken'] if e['abilityGameID']==1245593]; print('  putrid',len(pb))
    for s in sup:
        h=sorted((round(e['t']-s,2),sp[e['targetID']][:4]) for e in th if s-1<=e['t']<=s+9)
        a=sorted((round(e['t']-s,1),sp.get(e['targetID'],'?')[:4],e.get('stack',1)) for e in db if e['type'] in('applydebuff','applydebuffstack') and s<=e['t']<=s+25)
        print('   set %.1f thr %d %s'%(s,len(h),h)); print('       spores %d %s'%(len(a),a))
