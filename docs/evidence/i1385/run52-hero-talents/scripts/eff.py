import importlib.machinery, importlib.util, sys
from collections import defaultdict
loader = importlib.machinery.SourceFileLoader("stage_library", "/home/accoleon/wowmidnight/tools/stage-library/stage-library")
s_ = importlib.util.spec_from_loader("stage_library", loader); sl = importlib.util.module_from_spec(s_); sys.modules["stage_library"]=sl; loader.exec_module(sl)
t=sl.open_db2(sl.DB2_DIR)
names={r.id:r.get("Name") for r in t("SpellName").records}
want=set(int(x) for x in sys.argv[1:])
eff=defaultdict(list)
for r in t("SpellEffect").records:
    d=r.as_dict(); d["SpellID"]=r.parent_id
    if d["SpellID"] in want: eff[d["SpellID"]].append(d)
ao={}
for r in t("SpellAuraOptions").records:
    d=r.as_dict(); d["SpellID"]=r.parent_id
    if d["SpellID"] in want: ao[d["SpellID"]]=d
desc={}
try:
    for r in t("Spell").records:
        if r.id in want: desc[r.id]=r.as_dict()
except Exception as e: pass
for s in sys.argv[1:]:
    s=int(s)
    print("### %d %s"%(s,names.get(s)))
    if s in desc: print("   desc:", (desc[s].get("Field3") or "")[:400].replace("\n"," "))
    if s in ao: a=ao[s]; print("   proc chance %s ppm %s mask %s charges %s"%(a["ProcChance"],a["SpellProcsPerMinuteID"],a["ProcTypeMask1"],a["ProcCharges"]))
    for e in sorted(eff[s],key=lambda e:e["EffectIndex"]):
        print("   e%d eff%d aura%d bp%.2f misc%s/%s trig%d mask%s per%d"%(e["EffectIndex"],e["Effect"],e["EffectAura"],e["EffectBasePoints"],e["EffectMiscValue1"],e["EffectMiscValue2"],e["EffectTriggerSpell"],[e["EffectSpellClassMask%d"%i] for i in (1,2,3,4)],e["EffectAuraPeriod"]))
