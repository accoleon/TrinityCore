"""Per bot: when its talent build was applied against its first combat, from the slice's bot event log.

applied = the first Combat.spec.talent row with phase=selection (the commit's action bars loaded and the
          config is the bot's) or a direct apply row (no phase, ranks > 0).
first combat = the earlier of the stage's `.bots target` engage (Debug.test.target) and Combat.rotation.engage.
talent_pending = the engage row's talent_pending field (BotTalentMgr::HasPendingChange at the combat edge).
"""
import sqlite3, sys, json, re
db, pat = sys.argv[1], sys.argv[2]
since = int(sys.argv[3]) if len(sys.argv) > 3 else 0
c = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
print(__doc__.strip())
print(f"{'bot':12} {'applied_ms':>14} {'first_combat_ms':>16} {'delta_ms':>9} {'order':>14} {'pending@engage':>15}  build, holds")
n = bad = 0
for guid, name in sorted(c.execute("select guid,name from bot").fetchall(), key=lambda r: r[1]):
    if not re.fullmatch(pat, name):
        continue
    ev = c.execute("""select t,feature,type,payload from event where guid=? and t>=? and (
        (subsystem='Combat' and feature='spec' and type in ('talent','talent_hold'))
        or (subsystem='Combat' and feature='rotation' and type='engage')
        or (subsystem='Debug' and feature='test' and type='target')) order by t,id""", (guid, since)).fetchall()
    applied = combat = None; pend = '-'; build = ''; holds = []
    for t, feat, typ, p in ev:
        p = json.loads(p)
        if typ == 'talent' and applied is None and (p.get('phase') == 'selection' or ('phase' not in p and p.get('ranks', 0) > 0)):
            applied = t; build = p.get('build', '')
        elif typ in ('engage', 'target'):
            if combat is None:
                combat = t
            if typ == 'engage' and pend == '-':
                pend = str(p.get('talent_pending'))
        elif typ == 'talent_hold':
            holds.append(p['phase'] + (f"/{p['held_ms']}ms" if 'held_ms' in p else ''))
    if applied is None and combat is None:
        continue
    n += 1
    if applied and combat:
        order = 'talents first' if applied <= combat else 'COMBAT FIRST'
        delta = str(combat - applied)
    else:
        order = 'no combat' if applied else 'no apply'
        delta = '-'
    if order != 'talents first':
        bad += 1
    print(f"{name:12} {applied or '-':>14} {combat or '-':>16} {delta:>9} {order:>14} {pend:>15}  {build} {' '.join(holds)}")
print(f"bots {n}, talents first {n - bad}, other {bad}")
