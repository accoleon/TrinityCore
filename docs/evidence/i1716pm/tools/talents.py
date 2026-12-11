"""Decode a Blizzard talent loadout string against its spec tree: print the selected nodes' spells."""
import sys
sys.path.insert(0, '/home/accoleon/wowmidnight/dev-tools/wowdb2')
from wowdb2.db2 import open_table
B64 = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"
def bits(s):
    for ch in s:
        v = B64.index(ch)
        for i in range(6):
            yield (v >> i) & 1
def take(it, n):
    v = 0
    for i in range(n):
        v |= next(it) << i
    return v
tree = 795
nodes = sorted(r.id for r in open_table('TraitNode').records if r['TraitTreeID'] == tree)
xe = {}
for r in open_table('TraitNodeXTraitNodeEntry').records:
    xe.setdefault(r['TraitNodeID'], []).append((r['Index'], r['TraitNodeEntryID']))
ent = open_table('TraitNodeEntry').by_id
dfn = open_table('TraitDefinition').by_id
sp = open_table('SpellName').by_id
def spells_of(node):
    out = []
    for _, e in sorted(xe.get(node, [])):
        d = dfn.get(ent[e]['TraitDefinitionID']) if e in ent else None
        sid = d['SpellID'] if d is not None else 0
        out.append((sid, sp[sid]['Name'] if sid in sp else '?'))
    return out
for s in sys.argv[1:]:
    it = bits(s)
    ver, spec = take(it, 8), take(it, 16)
    take(it, 128)
    picked = []
    for n in nodes:
        if not take(it, 1):
            continue
        purchased = take(it, 1)
        rank = None; choice = 0
        if purchased:
            if take(it, 1):
                rank = take(it, 6)
            if take(it, 1):
                choice = take(it, 2)
        opts = spells_of(n)
        if not opts:
            continue
        o = opts[choice] if choice < len(opts) else opts[0]
        picked.append((o[0], o[1], purchased))
    ids = {p[0] for p in picked}
    print(s[:20], 'v', ver, 'spec', spec, 'n', len(picked), {k: (k in ids) for k in (64129, 132157, 121536, 373446, 73325, 19236, 108968, 390615)})
    if '-v' in sys.argv[0:1] or len(sys.argv) == 2:
        print(sorted(picked))
