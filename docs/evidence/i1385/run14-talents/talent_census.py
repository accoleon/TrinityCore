#!/usr/bin/env python3
"""Most common retail raid finder talent build per damage and healer spec, The Venomous Abyss (zone 53).

Reads the encounters' characterRankings (difficulty 1) and each ranked fight's playerDetails through the
stage-library client (cache keyed by the query text), encodes every player's talentTree into the client loadout
export string (stage-library Talents.encode, the BotTalentMgr decoder's inverse), keeps one row per character
(its latest sampled kill) and tallies the strings per spec. When no full string repeats, the pick is the sampled
build that agrees with the most per-node modal choices. Writes raw/players.tsv (no player names) and
builds.tsv / builds.json.
  talent_census.py [--fights N] [--pages N] [--offline]
"""
import argparse
import importlib.machinery
import importlib.util
import json
import sys
from collections import Counter, defaultdict
from pathlib import Path

ROOT = Path("/home/accoleon/wowmidnight")
HERE = Path(__file__).resolve().parent
loader = importlib.machinery.SourceFileLoader("stage_library", str(ROOT / "tools/stage-library/stage-library"))
spec_ = importlib.util.spec_from_loader("stage_library", loader)
sl = importlib.util.module_from_spec(spec_)
sys.modules["stage_library"] = sl
loader.exec_module(sl)

ap = argparse.ArgumentParser()
ap.add_argument("--fights", type=int, default=0)
ap.add_argument("--pages", type=int, default=2)
ap.add_argument("--offline", action="store_true")
a = ap.parse_args()

log = lambda m: print("census: " + m, file=sys.stderr)  # noqa: E731
wcl = sl.make_wcl(a.offline, sl.WCL_CACHE, 40, False)
specs, talents = sl.Specs(sl.DB2_DIR), sl.Talents(sl.DB2_DIR)
zinfo = sl.zone_info(wcl, 53)
encs = [e["id"] for e in zinfo["encounters"]]
fights, have = sl.collect_fights(wcl, encs, 1, a.pages, log)
picked = sl.pick_fights(wcl, fights, a.fights, "53|1")
try:
    chars, read = sl.sample_characters(wcl, specs, talents, picked, fights, log)
except sl.BudgetExhausted as e:
    log(str(e))
    sys.exit(2)
log("%d fights read, %d characters" % (read, len(chars)))

by_spec = defaultdict(list)
for rec in chars.values():
    by_spec[rec["spec"]].append(rec)

rows, out = [], {}
for spec_id in sorted(by_spec, key=lambda s: (specs.spec[s]["class_id"], specs.spec[s]["name"])):
    s = specs.spec[spec_id]
    if s["role"] == 0:   # tank
        continue
    recs = by_spec[spec_id]
    for r in recs:
        rows.append("%d\t%s\t%s\t%d\t%s\t%s" % (spec_id, specs.class_word(spec_id), specs.spec_word(spec_id),
                                                 fights[(r["code"], r["fight"])]["encounter"], r["code"] + "#%d" % r["fight"], r["talents"]))
    counts = Counter(r["talents"] for r in recs)
    best, n = counts.most_common(1)[0]
    method = "full build"
    agree = None
    if n < 2:
        nodes = Counter()
        decoded = {}
        for r in recs:
            d = talents.decode(r["talents"], spec_id)
            decoded[r["talents"]] = d["nodes"]
            for node, er in d["nodes"].items():
                nodes[(node, er)] += 1
        modal = {}
        for (node, er), c in nodes.items():
            if node not in modal or c > modal[node][1]:
                modal[node] = (er, c)
        def score(t):
            return sum(1 for node, er in decoded[t].items() if modal.get(node, (None,))[0] == er)
        best = max(counts, key=lambda t: (score(t), t))
        method = "per-node modal (medoid)"
        agree = "%d/%d nodes modal" % (score(best), len(decoded[best]))
    d = talents.decode(best, spec_id)
    out[spec_id] = {"class": specs.class_word(spec_id), "spec": specs.spec_word(spec_id), "name": s["name"],
                    "n": len(recs), "count": counts[best], "share": round(counts[best] / len(recs), 3),
                    "method": method, "agree": agree, "export": best, "hero_subtree": d["hero_subtree"],
                    "ranks": len(d["ranks"]), "distinct": len(counts)}

(HERE / "raw").mkdir(exist_ok=True)
(HERE / "raw" / "players.tsv").write_text("spec\tclass\tspec_name\tencounter\tfight\texport\n" + "\n".join(rows) + "\n")
(HERE / "builds.json").write_text(json.dumps(out, indent=1, sort_keys=True) + "\n")
lines = ["spec_id\tclass\tspec\tn\tcount\tshare\tdistinct\tmethod\thero_subtree\texport"]
for sid, b in out.items():
    lines.append("%d\t%s\t%s\t%d\t%d\t%.2f\t%d\t%s%s\t%d\t%s" % (sid, b["class"], b["spec"], b["n"], b["count"], b["share"],
                 b["distinct"], b["method"], " " + b["agree"] if b["agree"] else "", b["hero_subtree"], b["export"]))
(HERE / "builds.tsv").write_text("\n".join(lines) + "\n")
print("\n".join(lines))
print(sl.points_line(wcl), file=sys.stderr)
