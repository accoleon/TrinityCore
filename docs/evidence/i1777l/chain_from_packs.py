#!/usr/bin/env python3
"""The reference's trash pulls as our packs: den_ref.py's pairing on a before window, each of our packs given to the
reference pull holding most of its paired kills, and the chain = the pack_spawns of every pack of both parties given to
that pull (Group.pull rows, result pulling). Prints the grouping table and, with --sql, the bot_dungeon_pull_chain rows.

Usage: chain_from_packs.py <bots-events.sqlite> <since ms> <ref.json> <spawns.tsv> [--sql] [--split PULL:SPAWN,...]"""
import io, json, runpy, sqlite3, sys, contextlib
from collections import Counter, defaultdict
here = __file__.rsplit("/", 1)[0]
argv = sys.argv[1:5]
want_sql = "--sql" in sys.argv
with contextlib.redirect_stdout(io.StringIO()):
    sys.argv = [f"{here}/den_ref.py"] + argv
    g = runpy.run_path(f"{here}/den_ref.py", run_name="__main__")
results, rpulls = g["results"], g["rpulls"]
db = sqlite3.connect(f"file:{argv[0]}?mode=ro", uri=True)
names = dict(db.execute("select guid, name from bot"))
spawns_of = {}
for t, guid, payload in db.execute("select t, guid, payload from event where t >= ? and subsystem='Group' and feature='pull' "
                                   "and type='pull'", (int(argv[1]),)):
    p = json.loads(payload)
    if p.get("result") == "pulling":
        s = g["suffix_of"](names.get(guid, ""))
        spawns_of[(s, p["pull_n"])] = [int(x) for x in (p.get("pack_spawns") or "").split(",") if x]
chain = defaultdict(set)
table = defaultdict(lambda: defaultdict(list))
for s, res in results.items():
    votes = defaultdict(Counter)
    for q in res["pairs"]:
        votes[q["k"]["pack"]["pull_n"]][q["pull"]] += 1
    for n, c in sorted(votes.items()):
        pid, _ = c.most_common(1)[0]
        sp = spawns_of.get((s, n), [])
        chain[pid].update(sp)
        table[pid][s].append((n, len(sp)))
for pid in sorted(chain):
    rp = rpulls[pid]
    print(f"reference pull {pid:2d} {rp['name'][:24]:24s} enemies {len(rp['enemies']):2d}  chain spawns {len(chain[pid]):2d}  "
          + "  ".join(f"party {s}: packs " + ",".join(f"{n}({k})" for n, k in v) for s, v in sorted(table[pid].items())))
if want_sql:
    for pid in sorted(chain):
        if len(chain[pid]) < 2:
            continue
        for i, sp in enumerate(sorted(chain[pid])):
            print(f"(2825, {pid}, {i}, {sp}),")
