#!/usr/bin/env python3
"""DB2 checks over the literal spell ids of `contrib/bots/rotations/**/*.dsl`, offline.

    spellcheck.py [--dir contrib/bots/rotations] [--dbc DIR] [--wowdb2 DIR] [--all] [--quiet]
    compile_dsl.py --check-spells                      (the same run, through the compiler)
    dslcheck.py --check-engine                         (runs it after the engine comparison when DB2 is reachable)

Three checks, each reading the client's DB2 files through `dev-tools/wowdb2` (no network, no database):

* **exists** - every literal spell id a rule names (an action's id, a gate's spell argument) is a row of
  `SpellName`.
* **class** - a spell the bot casts or asks about with `knows`/`ready`/`affordable` (a `cast`/`cast_at` id
  or one of those gates) belongs to the file's class: a `SkillLineAbility` of one of the class's skill
  lines or with the class in its `ClassMask`, a `SpecializationSpells` row of one of its specs, a spec's
  mastery, a talent of the class's trait trees, or a spell those teach (`SpellLearnSpell`). A spell that
  only another spec of the class owns is reported as `other-spec`; one that only another class owns as
  `other-class`; one with no owner in the data (an item, racial or trigger spell) as `no-owner`, which
  `--all` lists and the default run only counts. A file with no single class (`0_any`, `_shared/recovery`)
  gets the existence check only.
* **empower** - `cast N ... empower R`: spell N has a `SpellEmpower` row and 1 <= R <= its
  `SpellEmpowerStage` count (the engine refuses the rotation otherwise: `BotRotationMgrDslParser.cpp` Parser).

The class of a file: its `spec` directive when that is a `ChrSpecialization` id; `100000 + class id` for the
`native` baseline rows; `_shared/leaving_<class>.dsl` for the class's leave block. Exit status 1 when any
`exists`, `empower`, `other-class` or `other-spec` finding stands.
"""

from __future__ import annotations

import os
import re
import subprocess
import sys
from collections import defaultdict

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dslcheck  # noqa: E402
from dsl_common import parser, tree_root  # noqa: E402

# Gates whose first argument is a spell id, split by what the check asks of it.
CAST_GATES = frozenset(("knows", "ready", "affordable"))   # a spell the bot casts: class-checked
AURA_GATES = frozenset((
    "has_aura", "has_my_aura", "aura_stacks", "aura_charges", "find_aura", "enemy_without_my_aura", "boss_missing_my_aura",
    "self_aura_remaining", "self_aura_amount_hp_pct", "target_aura", "target_aura_stacks", "target_aura_remaining", "own_aura_up",
    "weapon_imbued", "poison_class_up", "heal_not_needed", "dot_still_running", "effect_value"))
ACTION_VERBS = frozenset(("cast", "cast_at"))

CLASS_SKILL_CATEGORY = 7
_CLASS_FILE_RE = re.compile(r"^leaving_(.+)\.dsl$")


def find_wowdb2(explicit=None):
    """The `dev-tools/wowdb2` directory: --wowdb2, $WOWDB2_DIR, else the first ancestor of this tree that has one
    (a slice's tree sits under the repository's `stacks/active/<slice>/`)."""
    candidates = [explicit, os.environ.get("WOWDB2_DIR")]
    here = os.path.dirname(os.path.abspath(__file__))
    starts = [here, os.path.dirname(os.path.realpath(__file__))]
    try:   # a slice worktree lives under the runtime directory; its git dir names the repository
        common = subprocess.run(["git", "-C", here, "rev-parse", "--path-format=absolute", "--git-common-dir"],
                                capture_output=True, text=True, check=True).stdout.strip()
        starts.append(common)
    except (OSError, subprocess.CalledProcessError):
        pass
    for cur in starts:
        while cur != os.path.dirname(cur):
            cur = os.path.dirname(cur)
            candidates.append(os.path.join(cur, "dev-tools", "wowdb2"))
    for cand in candidates:
        if cand and os.path.isdir(os.path.join(cand, "wowdb2")):
            return os.path.abspath(cand)
    return None


class Db2:
    """The DB2 facts the checks read, loaded once."""

    def __init__(self, wowdb2_dir, dbc=None):
        sys.path.insert(0, wowdb2_dir)
        import wowdb2
        if dbc:
            os.environ["WOWDB2_DATA_DIR"] = dbc
        elif "WOWDB2_DATA_DIR" not in os.environ:
            default = os.path.join(os.path.dirname(os.path.dirname(wowdb2_dir)), "data", "dbc", "enUS")
            if os.path.isdir(default):
                os.environ["WOWDB2_DATA_DIR"] = default
        T = wowdb2.open_table
        self.names = set(T("SpellName").by_id)
        self.class_names = {}                       # lower snake name -> class id
        for row in T("ChrClasses").by_id.values():
            self.class_names[re.sub(r"\W+", "_", row["Name"].lower()).strip("_")] = row.id
        self.spec_class = {row.id: row["ClassID"] for row in T("ChrSpecialization").by_id.values()}
        self.class_spells = defaultdict(set)        # class id -> spells of the class
        self.spec_spells = defaultdict(set)         # spec id -> spells of that spec only
        self.owners = defaultdict(set)              # spell -> classes owning it
        self._load(T)
        stages = defaultdict(int)
        for row in T("SpellEmpowerStage").by_id.values():
            stages[row.parent_id] += 1
        self.empower_stages = {}
        for row in T("SpellEmpower").by_id.values():
            self.empower_stages[row["SpellID"]] = stages.get(row.id, 0)

    def _load(self, T):
        skill_cat = {row.id: row["CategoryID"] for row in T("SkillLine").by_id.values()}
        line_classes = defaultdict(int)
        for row in T("SkillRaceClassInfo").by_id.values():
            if skill_cat.get(row["SkillID"]) == CLASS_SKILL_CATEGORY and row["ClassMask"]:
                line_classes[row["SkillID"]] |= row["ClassMask"]

        def add(spell, cls):
            if spell:
                self.class_spells[cls].add(spell)
                self.owners[spell].add(cls)

        for row in T("SkillLineAbility").by_id.values():
            mask = row["ClassMask"] or line_classes.get(row["SkillLine"], 0)
            if not mask:
                continue
            for cls in range(1, 16):
                if mask & (1 << (cls - 1)):
                    add(row["Spell"], cls)
        for row in T("SpecializationSpells").by_id.values():
            cls = self.spec_class.get(row["SpecID"])
            if cls:
                add(row["SpellID"], cls)
                add(row["OverridesSpellID"], cls)
                self.spec_spells[row["SpecID"]].add(row["SpellID"])
        for row in T("ChrSpecialization").by_id.values():
            for key in ("MasterySpellID1",):
                add(row[key], row["ClassID"])
        # talents: the trait trees of a class skill line
        tree_class = {}
        for row in T("SkillLineXTraitTree").by_id.values():
            mask = line_classes.get(row["SkillLineID"], 0)
            for cls in range(1, 16):
                if mask & (1 << (cls - 1)):
                    tree_class[row["TraitTreeID"]] = cls
        node_class = {row.id: tree_class[row["TraitTreeID"]] for row in T("TraitNode").by_id.values()
                      if row["TraitTreeID"] in tree_class}
        entry_defs = {row.id: row["TraitDefinitionID"] for row in T("TraitNodeEntry").by_id.values()}
        defs = {row.id: row for row in T("TraitDefinition").by_id.values()}
        for row in T("TraitNodeXTraitNodeEntry").by_id.values():
            cls = node_class.get(row["TraitNodeID"])
            definition = defs.get(entry_defs.get(row["TraitNodeEntryID"]))
            if cls and definition is not None:
                for key in ("SpellID", "OverridesSpellID", "VisibleSpellID"):
                    add(definition[key], cls)
        # a spell an owned spell teaches
        for _ in range(2):
            for row in T("SpellLearnSpell").by_id.values():
                for cls in list(self.owners.get(row["SpellID"], ())):
                    add(row["LearnSpellID"], cls)

    def spec_of_other(self, spell, spec):
        cls = self.spec_class.get(spec)
        if spell in self.spec_spells.get(spec, ()):
            return False
        return any(spell in specs for other, specs in self.spec_spells.items()
                   if other != spec and self.spec_class.get(other) == cls)


def file_class(db2, srcdir, path, directives):
    """(class id or None, spec id or None) of a rotation file, for the class check."""
    rel = os.path.relpath(path, srcdir)
    top, name = rel.split(os.sep, 1)[0], os.path.basename(path)
    if top == "_shared":
        match = _CLASS_FILE_RE.match(name)
        return (db2.class_names.get(match.group(1)), None) if match else (None, None)
    if top.startswith("_"):
        return None, None
    spec = directives.get("spec", 0)
    if spec in db2.spec_class:
        return db2.spec_class[spec], spec
    if 100001 <= spec <= 100015 and spec - 100000 in db2.class_names.values():
        return spec - 100000, None
    return None, None


def rule_spells(rule):
    """[(kind, spell id, rank or None)] literal spell ids of one rule line: kind is cast / gate-cast / aura / pet."""
    toks = dslcheck.tokenize(rule)
    found = []
    for i, (kind, text) in enumerate(toks):
        nxt = toks[i + 1] if i + 1 < len(toks) else (None, None)
        after = toks[i + 2] if i + 2 < len(toks) else (None, None)
        if kind == "name" and text in ACTION_VERBS | {"pet_cast"} and nxt[0] == "num":
            rank = None
            for j in range(i + 2, len(toks) - 1):
                if toks[j][1] == "empower" and toks[j + 1][0] == "num":
                    rank = int(toks[j + 1][1])
            found.append(("pet" if text == "pet_cast" else "cast", int(nxt[1]), rank))
        elif (kind == "name" and nxt[1] == "(" and after[0] == "num"
              and (text in CAST_GATES or text in AURA_GATES)):
            found.append(("gate-cast" if text in CAST_GATES else "aura", int(after[1]), None))
    return found


def rule_lines(path):
    """[(lineno, rule text)] of one file; a rule is any non-comment line after the header, includes not expanded."""
    out = []
    with open(path, encoding="utf-8") as fh:
        for n, raw in enumerate(fh.read().splitlines(), 1):
            line = raw.strip()
            if not line or line.startswith("#") or line.split(None, 1)[0] in dslcheck.DIRECTIVES:
                continue
            if line.startswith("include "):
                continue
            out.append((n, line))
    return out


def check_tree(srcdir, db2):
    """Every finding: (severity, relpath, lineno, kind, spell, message). severity: error | info."""
    findings, stats = [], defaultdict(int)
    for root, dirs, files in os.walk(srcdir):
        dirs[:] = sorted(d for d in dirs if d not in ("_templates", "_fixtures"))
        for fname in sorted(files):
            if not fname.endswith(".dsl"):
                continue
            path = os.path.join(root, fname)
            rel = os.path.relpath(path, srcdir)
            if rel.startswith("_shared" + os.sep + "ready"):
                continue
            with open(path, encoding="utf-8") as fh:
                directives, _rules, _errs = dslcheck.split_document(fh.read())
            cls, spec = file_class(db2, srcdir, path, directives)
            for lineno, rule in rule_lines(path):
                try:
                    spells = rule_spells(rule)
                except SyntaxError:
                    continue
                for kind, spell, rank in spells:
                    stats["ids"] += 1
                    if spell not in db2.names:
                        findings.append(("error", rel, lineno, "exists", spell, "no SpellName row"))
                        continue
                    if rank is not None:
                        stages = db2.empower_stages.get(spell)
                        if stages is None:
                            findings.append(("error", rel, lineno, "empower", spell, "not an empower spell (no SpellEmpower row)"))
                        elif not 1 <= rank <= stages:
                            findings.append(("error", rel, lineno, "empower", spell, f"stage {rank} outside 1..{stages}"))
                    if kind not in ("cast", "gate-cast") or cls is None:
                        continue
                    stats["class-checked"] += 1
                    owners = db2.owners.get(spell, set())
                    if cls in owners:
                        if spec is not None and db2.spec_of_other(spell, spec):
                            findings.append(("error", rel, lineno, "other-spec", spell,
                                             f"spec {spec}: the spell belongs to another spec of the class only"))
                        continue
                    if owners:
                        names = ",".join(str(c) for c in sorted(owners))
                        findings.append(("error", rel, lineno, "other-class", spell,
                                         f"class {cls}: the spell belongs to class {names}"))
                    else:
                        findings.append(("info", rel, lineno, "no-owner", spell,
                                         "no class skill line, specialization, mastery or talent owns it"))
    return findings, stats


def run(srcdir, wowdb2_dir=None, dbc=None, show_all=False, quiet=False, out=print):
    """Print the findings; return 1 when an error finding stands, 2 when the DB2 data is unreachable."""
    directory = find_wowdb2(wowdb2_dir)
    if not directory:
        out("check-spells: dev-tools/wowdb2 not found (--wowdb2 DIR or $WOWDB2_DIR)")
        return 2
    try:
        db2 = Db2(directory, dbc)
    except Exception as exc:  # the data files are missing or unreadable
        out(f"check-spells: cannot read the DB2 data: {exc} (--dbc DIR or $WOWDB2_DATA_DIR)")
        return 2
    findings, stats = check_tree(srcdir, db2)
    findings = list(dict.fromkeys(findings))   # `knows(N) and ready(N) -> cast N` is one finding
    counts = defaultdict(int)
    for severity, rel, lineno, kind, spell, message in findings:
        counts[kind] += 1
        if (severity == "error" or show_all) and not quiet:
            out(f"{rel}:{lineno}: {kind} {spell}: {message}")
    errors = sum(1 for f in findings if f[0] == "error")
    summary = ", ".join(f"{k} {v}" for k, v in sorted(counts.items())) or "none"
    out(f"check-spells: {stats['ids']} literal spell id(s), {stats['class-checked']} class-checked; "
        f"findings: {summary}")
    return 1 if errors else 0


def main(argv=None):
    ap = parser("DB2 checks over the literal spell ids of the rotation files (exists, class/spec, empower stage).")
    ap.add_argument("--dir", default=os.path.join(str(tree_root()), "contrib", "bots", "rotations"))
    ap.add_argument("--dbc", help="the DB2 directory (default: the repository's data/dbc/enUS)")
    ap.add_argument("--wowdb2", help="the dev-tools/wowdb2 directory (default: found above this tree)")
    ap.add_argument("--all", action="store_true", help="also list the no-owner findings")
    ap.add_argument("--quiet", action="store_true", help="the summary line only")
    args = ap.parse_args(argv)
    return run(os.path.abspath(args.dir), args.wowdb2, args.dbc, args.all, args.quiet)


if __name__ == "__main__":
    sys.exit(main())
