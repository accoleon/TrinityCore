import os, sys, string
import json
lib = sys.argv[1]; out = sys.argv[2]
over = json.load(open(sys.argv[3])) if len(sys.argv) > 3 else {}
race = {"warrior":"Human","paladin":"Human","hunter":"Human","rogue":"Human","priest":"Human","deathknight":"Human","shaman":"Dwarf",
        "mage":"Human","warlock":"Human","monk":"Human","druid":"NightElf","demonhunter":"NightElf","evoker":"Dracthyr alliance"}
def name(i, prefix):
    cons, vow = "bdfgklmnprstvz", "aeiou"
    a, b = divmod(i, len(cons) * len(vow))
    s = cons[a % len(cons)] + vow[(a // len(cons)) % len(vow)] + cons[b % len(cons)] + vow[b // len(cons)]
    return prefix + s
for diff in sorted(os.listdir(os.path.join(lib, "the-venomous-abyss"))):
    d = os.path.join(lib, "the-venomous-abyss", diff)
    if not os.path.isdir(d): continue
    files = sorted(f for f in os.listdir(d) if f.endswith(".stage"))
    lines = ["# every %s template of the stage library, one bot each (check only)" % diff]
    bots = []
    for i, f in enumerate(files):
        lines.append("include library/the-venomous-abyss/%s/%s" % (diff, f))
    for i, f in enumerate(files):
        tpl = [l.split()[1] for l in open(os.path.join(d, f)) if l.startswith("template ")][0]
        cls = f.split("-")[0]
        r = over.get("library/the-venomous-abyss/%s/%s" % (diff, f), race[cls])
        bots.append("bot %s %s Male %s 90 from %s" % (name(i, "Lib" + diff[0].upper()), r, cls, tpl))
    open(os.path.join(out, "lib-%s.stage" % diff), "w").write("\n".join(lines + [""] + bots) + "\n")
    print(diff, len(files))
