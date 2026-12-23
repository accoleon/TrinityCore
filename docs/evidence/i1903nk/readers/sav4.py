import pickle,collections as C,statistics as st,bisect
L=pickle.load(open('log.pkl','rb')); sp=L['sp']; B=L['Buffs']; ab=L['ab']; ca=[e for e in L['Casts'] if e['sourceID']==8 and e.get('spellPower') and e['type']=='cast']; ct=[e['t'] for e in ca]
def cur(t): return ca[max(0,bisect.bisect_right(ct,t)-1)]
def on(s,who):
    r=[];a=None
    for e in B:
        if e['abilityGameID']==s and e['targetID']==who:
            if e['type']=='applybuff': a=e['t']
            elif e['type']=='removebuff' and a is not None: r.append((a,e['t'])); a=None
    return r
aw=on(31884,8); inn=lambda r,t:any(a<=t<=b for a,b in r)
ap=[e for e in B if e['abilityGameID']==1245369 and e['type']=='applybuff' and e.get('absorb')]
o=C.defaultdict(list)
for e in ap: o[sp[e['targetID']],inn(aw,e['t'])].append(e['absorb']/(2.8125*cur(e['t'])['spellPower']))
for k,v in sorted(o.items()): print(k,len(v),[round(x,2) for x in sorted(v)[::max(1,len(v)//8)]])
print('SP',st.median(c['spellPower'] for c in ca),'vers rating',st.median(c['versatility'] for c in ca))
for s in (414019,1241866,1239002,157128):
    q=C.defaultdict(list)
    for e in B:
        if e['abilityGameID']==s and e['type']=='applybuff' and e.get('absorb'): q[sp.get(e['targetID'])].append(e['absorb']/cur(e['t'])['spellPower'])
    print(ab.get(s),{k:(len(v),round(st.median(v),2)) for k,v in q.items()})
hl=[e for e in ca if e['abilityGameID'] in(19750,82326)]
apx=[(e['t'],e['targetID']) for e in B if e['abilityGameID']==1245369 and e['type']!='removebuff']; c=C.Counter()
for e in B:
    if e['abilityGameID']==1244893 and e['type']!='removebuff':
        t,tg=e['t'],e['targetID']; f=any(abs(t-x['t'])<.15 and x['targetID']==tg for x in hl); c[e['type'],'follow' if f else 'other',any(abs(t-x)<.1 and g==tg for x,g in apx)]+=1
print(c); print('beacon held s',{sp[i]:round(sum(z-a for a,z in on(1244893,i))) for i in sp})
