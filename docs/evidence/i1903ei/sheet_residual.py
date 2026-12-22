import importlib.machinery,importlib.util,sys,json,collections
import numpy as np
sys.path.insert(0,'/home/accoleon/wowmidnight/tools/lib')
l=importlib.machinery.SourceFileLoader('sl','/home/accoleon/wowmidnight/tools/stage-library/stage-library');s=importlib.util.spec_from_loader('sl',l);m=importlib.util.module_from_spec(s);sys.modules['sl']=m;l.exec_module(m)
gs=m.GearStats()
SPEC_CLASS={71:1,72:1,73:1,65:2,66:2,70:2,253:3,254:3,255:3,259:4,260:4,261:4,256:5,257:5,258:5,250:6,251:6,252:6,262:7,263:7,264:7,62:8,63:8,64:8,265:9,266:9,267:9,268:10,269:10,270:10,102:11,103:11,104:11,105:11,577:12,581:12,1480:12,1467:13,1468:13,1473:13}
D=json.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903ei/scratch/ci-all.json'))
rows=[]; un=collections.Counter()
for k,code,f,info in D:
    for c in info:
        if c.get('error') or not c.get('gear') or c.get('specID') not in SPEC_CLASS: continue
        for i,g in enumerate(c['gear']): g['slot']=i
        t,u=gs.gear_only(c['gear'],SPEC_CLASS[c['specID']])
        L={'crit':c['critSpell'],'haste':c['hasteSpell'],'mastery':c['mastery'],'versatility':c['versatilityDamageDone']}
        r={x:L[x]-t.get(x,0) for x in L}
        rows.append((k,code,f,c,t,L,r,len(u)))
print(len(rows))
for k,code,f,c,t,L,r,u in rows[:0]: pass
tot=[sum(r.values()) for *_,r,u in rows]
print('residual total quantiles',np.percentile(tot,[5,25,50,75,95]), 'unlogged',collections.Counter(u for *_,u in rows))
import pickle; pickle.dump(rows,open('/tmp/rows.pkl','wb'))
for k,code,f,c,t,L,r,u in rows[:25]:
    print(k,code[:5],c['specID'],{a:round(v) for a,v in r.items()},round(sum(r.values())),'unl',u,[a['name'] for a in c['auras'] if 'lask' in a['name'] or 'Rune' in a['name'] or 'Phial' in a['name']],[g['temporaryEnchant'] for g in c['gear'] if g.get('temporaryEnchant')])
