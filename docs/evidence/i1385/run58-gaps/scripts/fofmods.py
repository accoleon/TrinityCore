"""Every SpellEffect that modifies a spell's cooldown (aura 107/108 misc 11, aura 286, 342 haste-regen) and matches the class mask of
a target spell. usage: fofmods.py <class set> <mask1> <mask2> <mask3> <mask4>"""
import importlib.machinery, importlib.util, sys
loader = importlib.machinery.SourceFileLoader("stage_library", "/home/accoleon/wowmidnight/tools/stage-library/stage-library")
s_ = importlib.util.spec_from_loader("stage_library", loader); sl = importlib.util.module_from_spec(s_); sys.modules["stage_library"] = sl; loader.exec_module(sl)
tab = sl.open_db2(sl.DB2_DIR)
cs, *m = map(int, sys.argv[1:6]); m = [x & 0xffffffff for x in m]
cls = {(r.get("SpellID") or r.parent_id): r.get("SpellClassSet") for r in tab("SpellClassOptions").records}
names = {r.id: r.get("Name") for r in tab("SpellName").records}
for r in tab("SpellEffect").records:
    d = r.as_dict(); a = d.get("EffectAura"); mv = d.get("EffectMiscValue1")
    if isinstance(mv, (list, tuple)): mv = mv[0]
    masks = d.get("EffectSpellClassMask")
    if masks is None: masks = [d.get("EffectSpellClassMask%d" % i, 0) for i in range(1, 5)]
    masks = [x & 0xffffffff for x in masks]
    if not any(x & y for x, y in zip(masks, m)): continue
    sid = r.parent_id
    if cls.get(sid) != cs: continue
    if (a in (107, 108) and mv in (11,)) or a in (286, 342, 343, 453, 454, 148, 416, 417, 419, 420):
        print(sid, names.get(sid), 'eff', d.get("EffectIndex"), 'aura', a, 'misc', mv, 'bp', d.get("EffectBasePoints"))
