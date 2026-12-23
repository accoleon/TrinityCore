#!/usr/bin/env python3
"""The `world_quest_condition` rows from the client's data: world_quest_condition_rows.py < "ID QuestInfoID" lines of quest_template

QuestV2CliTask names a PlayerCondition per task quest (field 5); the client shows a world quest only to a character that meets it.
Run with -B; reads the client's DB2 files through docs/evidence/i1378a/db2_rows.py.
"""
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "i1378a"))
from db2_rows import rows  # noqa: E402


def main():
    modifiers = {i: r["Modifiers"] for i, r in rows("QuestInfo")}
    types = dict(map(int, line.split()[:2]) for line in sys.stdin if line[:1].isdigit())
    known = {i for i, _ in rows("PlayerCondition")}
    out = sorted((quest, task["Field5"]) for quest, task in rows("QuestV2CliTask")
                 if quest in types and modifiers.get(types[quest], 0) & 0x510 == 0x100 and task["Field5"] in known)
    print(len(out), "rows", file=sys.stderr)
    cells = ["(%d, %d)" % row for row in out]
    lines = [", ".join(cells[i:i + 8]) for i in range(0, len(cells), 8)]
    print("INSERT INTO `world_quest_condition` (`QuestId`, `PlayerConditionId`) VALUES\n" + ",\n".join(lines) + ";")


if __name__ == "__main__":
    main()
