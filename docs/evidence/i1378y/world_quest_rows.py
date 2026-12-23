#!/usr/bin/env python3
"""The `world_quest` rows from the client's data: world_quest_rows.py < "ID QuestInfoID" lines of quest_template

QuestV2CliTask names a WorldStateExpression per task quest (field 18); a world quest is on the client's map while it holds.
A row is the expression's first comparison, `world state == value`, when the rest is joined with "and".
Run with -B; reads the client's DB2 files through docs/evidence/i1378a/db2_rows.py.
"""
import collections
import os
import struct
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "i1378a"))
from db2_rows import rows  # noqa: E402

WORLD_STATE, CONSTANT, EQUAL, OR, XOR = 2, 1, 1, 2, 3


def first_comparison(expression):
    """(world state, value) of `enabled, ws, no operator, ==, constant, no operator, logic ...`, else None"""
    data = bytes.fromhex(expression)
    if len(data) < 15 or data[0] != 1 or data[1] != WORLD_STATE or data[6] or data[7] != EQUAL or data[8] != CONSTANT:
        return None
    if data[13] or data[14] in (OR, XOR):
        return None
    return struct.unpack_from("<i", data, 2)[0], struct.unpack_from("<i", data, 9)[0]


def main():
    modifiers = {i: r["Modifiers"] for i, r in rows("QuestInfo")}
    types = dict(map(int, line.split()[:2]) for line in sys.stdin if line[:1].isdigit())
    expressions = {i: r["Expression"] for i, r in rows("WorldStateExpression")}
    out, skipped = [], collections.Counter()
    for quest, task in rows("QuestV2CliTask"):
        if quest not in types or modifiers.get(types[quest], 0) & 0x510 != 0x100:
            continue
        pair = first_comparison(expressions.get(task["Field18"], ""))
        if pair:
            out.append((pair[0], pair[1], quest))
        else:
            skipped["no expression" if not task["Field18"] else "another form"] += 1
    out.sort()
    print(len(out), "rows, skipped", dict(skipped), file=sys.stderr)
    cells = ["(%d, %d, %d)" % (q, ws, v) for ws, v, q in out]
    lines = [", ".join(cells[i:i + 6]) for i in range(0, len(cells), 6)]
    print("INSERT INTO `world_quest` (`QuestId`, `VariableId`, `Value`) VALUES\n" + ",\n".join(lines) + ";")


if __name__ == "__main__":
    main()
