#!/usr/bin/env python3
"""builds.json -> the characters migration of `<spec>-default` named builds (damage and healer specs)."""
import json
import sys
from collections import Counter
from pathlib import Path

HERE = Path(__file__).resolve().parent
builds = {int(k): v for k, v in json.loads((HERE / "builds.json").read_text()).items()}
out = Path(sys.argv[1])
words = Counter(b["spec"].lower() for b in builds.values())
legacy = {1467: "devastation-default", 1480: "devourer-default", 265: "affliction-default"}
rows, names = [], []
for sid in sorted(builds):
    b = builds[sid]
    spec = b["spec"].lower()
    name = legacy.get(sid) or ("%s-default" % spec if words[spec] == 1 else "%s-%s-default" % (b["class"].lower(), spec))
    src = "Warcraft Logs The Venomous Abyss raid finder: most common %s, %d of %d players" % (
        "full build" if b["method"] == "full build" else "build by per-node modal choice", b["count"], b["n"])
    rows.append("('%s',%d,'%s','%s')" % (name, sid, b["export"], src))
    names.append("'%s'" % name)
text = """-- Default named talent builds (BotTalentMgr::FindDefaultNamed) for every damage and healer spec: the most common
-- full loadout of the retail players in The Venomous Abyss raid finder kills (Warcraft Logs playerDetails talentTree,
-- one row per character), encoded as the client loadout export string. A `<name>-default` row replaces the compiled
-- leveling build at the maximum level, and is the build at every level for a spec without one.
DELETE FROM `bot_talent_named_build` WHERE `name` LIKE '%%-default';
INSERT INTO `bot_talent_named_build` (`name`,`spec_id`,`export_string`,`source`) VALUES
%s;
""" % ",\n".join(rows)
out.write_text(text)
print("\n".join(names))
