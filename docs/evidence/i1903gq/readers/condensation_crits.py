"""which absorbs come in two sizes on the same member (critical shields)?"""
import pickle,collections,glob,statistics as st
A=collections.defaultdict(list); N={}
for f in glob.glob('/tmp/gq/ref-*.pkl'):
    d=pickle.load(open(f,'rb')); N.update(d['names'])
    for e in d['buffs']:
        if e['type']=='applybuff' and e.get('absorb') and e['targetID'] in d['players']: A[(e['abilityGameID'],d['key'],d['players'][e['targetID']]['spec'])].append(e['absorb'])
S=collections.defaultdict(list)
for k,v in A.items():
    if len(v)<8: continue
    m=min(st.median([x for x in v if x<=st.median(v)]),st.median(v)); hi=sum(1.7*m<x<2.5*m for x in v)/len(v); S[k[0]].append((k[1],k[2].split('-')[1],len(v),round(m/1e3),round(hi,2)))
for s,v in S.items(): print(s,N.get(s),v[:7])
