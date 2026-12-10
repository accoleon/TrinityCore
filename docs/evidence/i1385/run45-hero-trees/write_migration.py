import json, sys
import glob
c = {}
for f in glob.glob(sys.argv[1] + "/census-*.json"):
    d = json.load(open(f)); c[str(d["_sid"])] = d
out = sys.argv[2]
names = {265: "affliction-default", 73: "warrior-protection-default", 269: "windwalker-default", 256: "discipline-default"}
rows = []
for sid in (265, 73, 269, 256):
    if str(sid) not in c or c[str(sid)]["export"] == c[str(sid)]["old"]: continue
    b = c[str(sid)]
    src = "Warcraft Logs Nek'zali raid finder: most common %s, %d of %d players, median %s %d" % (b["method"] if False else "full loadout", b["count"], b["sampled"], b["metric"], round(b["median_amount"]))
    rows.append("('%s',%d,'%s','%s')" % (names[sid], sid, b["export"], src.replace("'", "''")))
text = """-- Default named talent builds of Affliction, Protection warrior, Windwalker and Discipline: the most common full loadout of the
-- Warcraft Logs reference players of the Nek'zali raid finder kill (encounter 3470), client loadout export string. It replaces the
-- Venomous Abyss sample's row (or the compiled build, for Protection warrior).
DELETE FROM `bot_talent_named_build` WHERE `name` IN (%s);
INSERT INTO `bot_talent_named_build` (`name`,`spec_id`,`export_string`,`source`) VALUES
%s;
""" % (", ".join(r.split(",")[0].lstrip("(") for r in rows), ",\n".join(rows))
open(out, "w").write(text)
