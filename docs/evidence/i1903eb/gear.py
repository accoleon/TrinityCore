import importlib.machinery,importlib.util,sys,json,glob
sys.path.insert(0,'/home/accoleon/wowmidnight/tools/lib')
l=importlib.machinery.SourceFileLoader('sl','/home/accoleon/wowmidnight/tools/stage-library/stage-library');s=importlib.util.spec_from_loader('sl',l);m=importlib.util.module_from_spec(s);sys.modules['sl']=m;l.exec_module(m)
gs=m.GearStats(); ci=json.load(open(glob.glob('/tmp/tmp.VlUjsvttjs/ci.json')[0]))
CL={268:10,103:11,264:7,71:1,260:4}
for c in ci:
    [g.__setitem__('slot',i) for i,g in enumerate(c['gear'])]
    t,_=gs.gear_only(c['gear'],CL[c['specID']]); print(c['specID'],'gear',{k:round(v) for k,v in t.items()},'| logged',{k:c[k] for k in('critSpell','hasteSpell','mastery','versatilityDamageDone','avoidance','leech','stamina','armor')})
