import sys; sys.path.insert(0,'/tmp')
import open_archives,collections,pickle,json
L=open_archives.L; mpc=L.mpc
for i,lab in(('26582959','+24'),('27596246','+25'),('27700909','+22')):
    r=mpc.resolve_ref(i,mpc.WclCache(L.RT/"cache"/"warcraftlogs")); pl=r.players(); act,ab=r.master(); hi=L.ref(i).hi
    c=collections.Counter(); d=collections.Counter()
    for e in r.events('Casts','Friendlies',0,hi):
        if e['type']=='cast' and e['abilityGameID'] in(77130,2782,218164,383013,475,2908): c[pl.get(e['sourceID'],{}).get('spec'),ab.get(e['abilityGameID'])]+=1
    try:
        for e in r.events('Dispels','Friendlies',0,hi,check=False): d[pl.get(e.get('sourceID'),{}).get('spec'),ab.get(e.get('extraAbilityGameID'))]+=1
    except Exception as x: d=str(x)
    print(lab,round(hi),dict(c),d)
c=collections.Counter(); el=collections.Counter()
for k in('dn','dj','df','dd','dg'):
    F=pickle.load(open(f'/tmp/fi/g_{k}.pkl','rb')); H=pickle.load(open(f'/tmp/fs/h_{k}.pkl','rb'))
    for f,o in zip(F,H):
        if not o or len(f['life'])<7: continue
        el['s']+=f['o']['fight_s']
        for s,n,sp in f['casts']:
            if sp in(77130,2782,218164): c[f['role'][n],sp]+=1
        for s,fe,ty,q in o['ev']:
            if fe=='dispel' and ty=='cast': c['healer removed',q['spell'],q['aura'],q['result']]+=1
print(el,c.most_common(30))
