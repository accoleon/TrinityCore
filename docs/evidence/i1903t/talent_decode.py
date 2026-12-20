#!/usr/bin/env python3
"""Decode a talent loadout export string into (node, entry, spell, rank) rows from the client DB2.

Usage: talent_decode.py <tree id> <export string>
The bit stream is the client's ImportExport format: version 8 bits, specialization 16, tree hash 128,
then per tree node in ascending node id: selected 1 [purchased 1 (version 2)] [partially ranked 1, rank 6]
[choice 1, choice index 2].
"""
import base64, os, sys
sys.path.insert(0, '/home/accoleon/wowmidnight/dev-tools/wowdb2')
from wowdb2.db2 import DB2

ALPH = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"

def bits(s):
    for ch in s:
        v = ALPH.index(ch)
        for i in range(6):
            yield (v >> i) & 1

def main():
    tree, s = int(sys.argv[1]), sys.argv[2]
    it = bits(s)
    def rd(n):
        v = 0
        for i in range(n):
            v |= next(it) << i
        return v
    ver = rd(8); spec = rd(16); rd(128)
    nodes = sorted(r.id for r in DB2.open('TraitNode').records if r['TraitTreeID'] == tree)
    xe = {}
    for r in DB2.open('TraitNodeXTraitNodeEntry').records:
        xe.setdefault(r['TraitNodeID'], []).append((r['Index'], r['TraitNodeEntryID']))
    ent = DB2.open('TraitNodeEntry').by_id
    dfn = DB2.open('TraitDefinition').by_id
    sn = DB2.open('SpellName').by_id
    print(f"# version {ver} spec {spec} tree {tree} nodes {len(nodes)}")
    for n in nodes:
        if not rd(1):
            continue
        purchased = rd(1) if ver >= 2 else 1
        rank = None
        if purchased:
            if rd(1):
                rank = rd(6)
            choice = rd(2) if rd(1) else 0
        else:
            choice = 0
        es = sorted(xe.get(n, []))
        if not es:
            print(n, '?'); continue
        e = es[min(choice, len(es) - 1)][1]
        er = ent.get(e)
        d = dfn.get(er['TraitDefinitionID']) if er else None
        spell = d['SpellID'] if d else 0
        name = sn[spell]['Name'] if spell in sn else ''
        if rank is None:
            rank = er['MaxRanks'] if er else 1
        print(f"{n}\t{e}\t{spell}\t{rank}\t{'granted' if not purchased else 'purchased'}\t{name}")

main()
