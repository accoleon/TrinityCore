import sys,json,re,glob,pickle,subprocess,collections
W='/home/accoleon/wowmidnight/dev-tools/wowdb2/bin/wowdb2'
names={}; R=collections.defaultdict(list); n=collections.Counter()
for f in sorted(glob.glob('/tmp/gq/ref-*.pkl')):
    d=pickle.load(open(f,'rb')); names.update(d['names']); st={}
    ab=collections.defaultdict(list)
    for e in d['abs']: ab[(e['abilityGameID'],e['targetID'],e['sourceID'])].append((e['t'],e['amount']))
    for e in d['buffs']:
        k=(e['abilityGameID'],e['targetID'],e.get('sourceID'))
        if e['type']=='applybuff': st[k]=[e['t'],e['absorb']]; 
        elif e['type']=='removebuff': st.pop(k,None)
        elif e['type'] in('refreshbuff','applybuffstack') and k in st:
            t,a=st[k]; used=sum(x for y,x in ab[k] if t<=y<=e['t']); left=a-used
            R[k[0]].append((d['key'],round(a/1e3),round(left/1e3),round(e['absorb']/1e3))); st[k]=[e['t'],e['absorb']]
for s,v in R.items():
    e=json.loads(subprocess.run([W,'--json','find','SpellEffect','--where',f'SpellID={s}','--where','EffectAura=69'],capture_output=True,text=True).stdout or '[]')
    print(s,names.get(s),'points stack' if any(x['EffectAttributes']&512 for x in e) else 'plain',len(v),'(amount before, left, after)',[x[1:] for x in v[:10]])
