"""Compare a staged stage file's bots (talents, gear slot lines) with a saved file of the same bots.
usage: compare.py <source.stage> <saved.stage> [<include dir>]"""
import sys, os, re
def blocks(path, incdir=None, templates=None):
    templates = {} if templates is None else templates
    bots, cur, nested = {}, None, None
    for raw in open(path):
        line = raw.split("#", 1)[0].rstrip() if not raw.lstrip().startswith("#") else ""
        if not line.strip():
            continue
        if not line[0].isspace():
            w = line.split()
            nested = None
            if w[0] == "include" and incdir:
                blocks(os.path.join(incdir, w[1]), incdir, templates)
                cur = None
            elif w[0] == "template":
                cur = templates.setdefault(w[1], {"gear": {}, "talents": None})
            elif w[0] == "bot":
                cur = bots.setdefault(w[1], {"gear": {}, "talents": None})
                if "from" in w:
                    t = templates[w[w.index("from") + 1]]
                    cur["gear"] = dict(t["gear"]); cur["talents"] = t["talents"]
            else:
                cur = None
            continue
        if cur is None:
            continue
        s = line.strip()
        ind = len(line) - len(line.lstrip())
        if ind <= 2:
            nested = s.split()[0]
            if nested == "talents":
                cur["talents"] = s.split()[1]
            continue
        if nested == "gear":
            slot, rest = s.split("=", 1)
            f = dict(kv.split("=", 1) for kv in rest.split(",")[1:] if "=" in kv)
            cur["gear"][slot] = (f.get("id"), tuple(sorted(f.get("bonus_id", "").split("/"))) if f.get("bonus_id") else (),
                                 f.get("enchant_id", ""), f.get("gem_id", ""))
    return bots
src = blocks(sys.argv[1], sys.argv[3] if len(sys.argv) > 3 else None)
got = blocks(sys.argv[2])
bad = 0
for name, want in src.items():
    have = got.get(name)
    if not have:
        print("%-14s not in the saved file" % name); bad += 1; continue
    diffs = []
    for slot in sorted(set(want["gear"]) | set(have["gear"])):
        if want["gear"].get(slot) != have["gear"].get(slot):
            diffs.append("%s: file %s saved %s" % (slot, want["gear"].get(slot), have["gear"].get(slot)))
    tal = "talents equal" if want["talents"] == have["talents"] else "talents DIFFER"
    if want["talents"] != have["talents"]: diffs.append("talents file %s saved %s" % (want["talents"], have["talents"]))
    print("%-14s gear %2d/%2d slots equal (item, bonus ids, enchant, gems), %s" % (name, sum(1 for s in want["gear"] if want["gear"][s] == have["gear"].get(s)), len(want["gear"]), tal))
    for d in diffs:
        print("    " + d)
    bad += bool(diffs)
print("bots compared %d, with a difference %d" % (len(src), bad))
