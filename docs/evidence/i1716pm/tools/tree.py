import sys, ast
sys.path.insert(0, '/home/accoleon/wowmidnight/dev-tools/wowdb2')
from wowdb2.db2 import open_table
tree = 795
nodes = {r.id: r for r in open_table('TraitNode').records if r['TraitTreeID'] == tree}
xe = {}
for r in open_table('TraitNodeXTraitNodeEntry').records:
    xe.setdefault(r['TraitNodeID'], []).append((r['Index'], r['TraitNodeEntryID']))
ent = open_table('TraitNodeEntry').by_id
dfn = open_table('TraitDefinition').by_id
sp = open_table('SpellName').by_id
edges = [(r['LeftTraitNodeID'], r['RightTraitNodeID']) for r in open_table('TraitEdge').records if r['LeftTraitNodeID'] in nodes]
def names(n):
    out = []
    for _, e in sorted(xe.get(n, [])):
        d = dfn.get(ent[e]['TraitDefinitionID']) if e in ent else None
        sid = d['SpellID'] if d is not None else 0
        out.append(sp[sid]['Name'] if sid in sp else '?')
    return '/'.join(out)
want = sys.argv[1:]
for n, r in sorted(nodes.items()):
    nm = names(n)
    if any(w in nm for w in want):
        par = [names(a) for a, b in edges if b == n]
        ch = [names(b) for a, b in edges if a == n]
        print(n, nm, 'pos', r['PosX'], r['PosY'], 'sub', r['TraitSubTreeID'], 'parents', par, 'children', ch)
