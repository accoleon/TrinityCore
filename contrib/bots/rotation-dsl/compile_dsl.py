#!/usr/bin/env python3
"""Compile `contrib/bots/rotations/**/*.dsl` into the `bot_rotation_strategies` rows (SQL).

The DSL is the **source** of a strategy: one file per `(strategy, spec)`,
`contrib/bots/rotations/<strategy>/<spec>_<slug>.dsl`, whose header directives are that row's own
policy columns and whose rules are its `rotation` text. This tool is the *build step*: it loads
every file, validates it against the executable grammar (`dslcheck.py` beside it) and against its
own name, and emits the SQL that adds or updates the rows.

    compile_dsl.py [--dir contrib/bots/rotations] [--migrations sql/updates/characters/master]
                   [--migration [FILE] | --verify-migrations | --check-spells | --out FILE (--write | --check)] [--quiet]

The tree's characters migrations are the delivery, through **one** of them: the
`<id>_characters_bot_rotation_generated.sql` file writes both tables whole - `DROP`, `CREATE` and every
row, sorted by `(name, spec_id)`. `--migration` regenerates it in place (`--migration FILE` names it once,
under a freshly allocated id); the updater re-applies a migration whose content changed, so every
database ends at the current source. `--verify-migrations` refuses a generated file that differs from
the source (naming each differing row and its `.dsl`), a second generated file, and any other migration
that writes the two tables.

It **reports by default and writes nothing**; `--write` writes `--out` (the whole table); `--check`
compiles to a temporary file, diffs it against `--out` when that file exists, and re-reads the
emitted SQL to verify it. It **refuses loudly**: one file the grammar rejects, one file whose name disagrees
with its directives, or two files claiming one `(strategy, spec)` refuses the *whole* run (exit
1, nothing written, every problem printed as `file:line: what` + the fix).

What it deliberately does **not** do: it never opens a MySQL connection (the SQL is the delivery
mechanism, the updater applies it), and it never decides which strategy a bot plays - that is
`BotRotationMgr`'s resolution (exact `(name, spec)`, else `(name, 0)`, else refuse).

The row's columns, in the DDL's order (and the engine's SELECT, `CHAR_SEL_BOT_ROTATION_STRATEGIES`):

    name, spec_id, comment, threat_ceiling, threat_ceiling_aoe, hold_tank_swing,
    wait_for_attack_ms, out_of_melee_rotation, posture, posture_from, melee_while_aura, boss_melee_from, ready, rotation

`ready` (item 669) is the spec's ready_for_combat condition: the file's own `ready <condition>`
line, else the one line of `_shared/ready.dsl`. It is never NULL.

An absent directive means the column's NULL where the column is NULL-able (NULL = "inherit
`Bot.Assist.*`"), else the column's own DEFAULT 0 - never a guess. `comment` is NOT NULL, so an
absent `comment` is the empty string.
"""

from __future__ import annotations

import difflib
import os
import re
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from dsl_common import atomic_write, parser, sql_literal, tree_root  # noqa: E402

import dslcheck  # noqa: E402  (the executable grammar - the DSL's specification)

_REPO = str(tree_root())
_SOURCE_DIR = os.path.join("contrib", "bots", "rotations")
_MIGRATIONS_DIR = os.path.join("sql", "updates", "characters", "master")

TABLE = "bot_rotation_strategies"

# Item 810: the target layer's mapping rows - (strategy, spec, situation) -> a block of
# `_targeting/` - emitted beside the rotation rows from the same files.
TARGET_TABLE = "bot_target_strategies"
TARGET_COLUMNS = ("strategy", "spec_id", "situation", "block", "rules")
_TARGETING_DIR = "_targeting"

# The columns of one row, in the DDL's order.
COLUMNS = ("name", "spec_id", "comment", "threat_ceiling", "threat_ceiling_aoe",
           "hold_tank_swing", "wait_for_attack_ms", "out_of_melee_rotation", "posture", "posture_from", "melee_while_aura", "boss_melee_from", "ready", "rotation")

# An absent directive -> NULL: the column is NULL-able and NULL means "inherit `Bot.Assist.*`".
NULL_WHEN_ABSENT = ("threat_ceiling", "threat_ceiling_aoe", "wait_for_attack_ms", "posture", "posture_from",
                    "melee_while_aura", "boss_melee_from")
# An absent directive -> the column's own DEFAULT 0 (these columns are NOT NULL).
ZERO_WHEN_ABSENT = ("hold_tank_swing", "out_of_melee_rotation")
# The DDL's widths, so a row the server cannot store is refused here and not when it is applied.
MAX_LEN = {"name": 32, "comment": 255}
SPEC_MAX = 0xFFFFFFFF

_FILENAME_RE = re.compile(r"^(\d+)_(.+)\.dsl$")

# Roadmap item 471: `include _shared/<name>.dsl` splices a shared block (bare rules, no header,
# no nested include) into the row at that line. The splice happens here, so the SQL row carries the
# expanded rules and the engine never learns the directive. A directory whose name starts with `_`
# holds shared blocks, never a strategy, so the walk skips it.
_INCLUDE_RE = re.compile(r"^\s*include\s+(\S+)((?:\s+\S+)*)\s*$")
_SHARED_PREFIX = "_"
# A parameterised include: `include _kits/<kit>.dsl <arg> ...` splices the kit's rules with `$1`..`$n`
# replaced by the line's words. A kit is rule text only: its comments are dropped and the include line
# leaves no `# include` marker, so the row carries exactly the rules the long form would have written.
_KIT_DIR = "_kits"
_KIT_ARG_RE = re.compile(r"\$(\d+)")
# Item 669: `_shared/ready.dsl` is the default `ready` condition - one `ready <condition>` line plus
# comments. It is read directly by this compiler, never spliced: `include` refuses it.
_READY_FILE = os.path.join(_SHARED_PREFIX + "shared", "ready.dsl")

_GRAMMAR_FIX = ("fix: correct the rule; the grammar is contrib/bots/rotation-dsl/README.md "
                "(dslcheck.py is the executable reference)")
_ABSENT_FIX = "fix: add the directive to the header, or drop the line if it was not meant"


def _rel(path):
    """A path as a reviewer reads it, for messages - relative to cwd when it is below it."""
    rel = os.path.relpath(path)
    return path if rel.startswith(os.pardir) else rel


def _repo_rel(path):
    """A path in the emitted SQL - relative to the repo root, so the file does not depend on
    the cwd the compiler happened to be run from (`--check` must not see a spurious diff)."""
    rel = os.path.relpath(path, _REPO)
    return path if rel.startswith(os.pardir) else rel


def _directive_line(text, name):
    """The 1-based line of the header's `name` directive, or 0 when the file has none."""
    header = True
    for lineno, raw in enumerate(text.splitlines(), 1):
        line = raw.strip()
        if not line or line.startswith("#"):
            continue
        token = line.split(None, 1)[0]
        if token == name:
            return lineno
        if header and token not in dslcheck.DIRECTIVES:
            header = False       # the header ended; a later directive does not count
    return 0


def _rotation_lines(text):
    """The rotation: the file's lines minus the header directives, blanks dropped, stripped.

    Comments are **kept** in the rotation - its reader (`BotRotationDsl`, roadmap item 267) treats
    `#` as a comment and requires every other non-blank line to parse - so a tuner's note next
    to a rule survives into the DB row instead of being dropped by the build step.
    """
    out, header = [], True
    for raw in text.splitlines():
        line = raw.strip()
        if not line:
            continue
        if header and line.split(None, 1)[0] in dslcheck.DIRECTIVES:
            continue
        if not line.startswith("#"):
            header = False
        out.append(line)
    return out


class _Problems(list):
    """Every refusal of one run, each `(path, lineno, line, message)`."""

    def add(self, path, lineno, line, message):
        self.append((path, lineno, line, message))

    def print(self):
        for path, lineno, line, message in self:
            where = f"{_rel(path)}:{lineno}" if lineno else _rel(path)
            print(f"{where}: {message}")
            if line:
                print(f"    {line}")


def _kit_block(target, path, lineno, line, args, mine):
    """The rules of one kit with `$n` replaced by `args`, or None with a refusal in `mine`."""
    with open(target, encoding="utf-8") as fh:
        kit = fh.read()
    rules = []
    for n, raw in enumerate(kit.splitlines(), 1):
        stripped = raw.strip()
        if not stripped or stripped.startswith("#"):
            continue
        if _INCLUDE_RE.match(stripped) or stripped.split(None, 1)[0] in dslcheck.DIRECTIVES:
            mine.add(target, n, stripped, "a kit holds rules only - no directive, no include")
            continue
        rules.append(stripped)
    wanted = max((int(m) for rule in rules for m in _KIT_ARG_RE.findall(rule)), default=0)
    if len(args) != wanted:
        mine.add(path, lineno, line, f"{_rel(target)} takes {wanted} argument(s), the include gives "
                 f"{len(args)} (fix: `include {_rel(target)}` followed by {wanted} word(s))")
        return None
    block = [_KIT_ARG_RE.sub(lambda m: args[int(m.group(1)) - 1], rule) for rule in rules]
    for _n, bad, error in dslcheck.parse("\n".join(block)):
        mine.add(path, lineno, bad, f"{error} (in the kit {_rel(target)} with {' '.join(args)!r}; {_GRAMMAR_FIX})")
    return block


def _include_block(srcdir, path, lineno, line, rel, mine, args=()):
    """The rule lines of one shared block (comments kept), or None with a refusal in `mine`."""
    target = os.path.normpath(os.path.join(srcdir, rel))
    if (not rel.startswith(_SHARED_PREFIX) or os.path.dirname(target) == srcdir
            or not target.startswith(srcdir + os.sep) or not target.endswith(".dsl")):
        mine.add(path, lineno, line, f"include must name a .dsl under a `{_SHARED_PREFIX}*/` "
                 f"directory of {_rel(srcdir)}/ (fix: e.g. `include _shared/recovery.dsl`)")
        return None
    if os.path.normpath(rel) == _READY_FILE:
        mine.add(path, lineno, line, f"{rel} is the default `ready` condition, read by the compiler "
                 "and never included (fix: drop the include; a file's own `ready <condition>` line "
                 "overrides it)")
        return None
    if not os.path.isfile(target):
        mine.add(path, lineno, line, f"no such shared block: {_rel(target)} (fix: create it or "
                 f"correct the path)")
        return None
    if os.path.relpath(target, srcdir).split(os.sep)[0] == _KIT_DIR:
        return _kit_block(target, path, lineno, line, args, mine)
    if args:
        mine.add(path, lineno, line, f"only a `{_KIT_DIR}/` kit takes arguments (fix: drop the words "
                 f"after {rel})")
        return None
    with open(target, encoding="utf-8") as fh:
        shared = fh.read()
    block = []
    for n, raw in enumerate(shared.splitlines(), 1):
        stripped = raw.strip()
        if not stripped:
            continue
        if _INCLUDE_RE.match(stripped) or stripped.split(None, 1)[0] in dslcheck.DIRECTIVES:
            mine.add(target, n, stripped, "a shared block holds rules only - no directive, no "
                     "nested include (fix: move it to the including file)")
            continue
        block.append(stripped)
    for _n, bad, error in dslcheck.parse("\n".join(block)):
        mine.add(target, 0, bad, f"{error} (in the shared block; {_GRAMMAR_FIX})")
    return block


def _load_ready_default(srcdir, problems):
    """`_shared/ready.dsl` -> the default `ready` condition, or None with refusals in `problems`.

    The file holds exactly one `ready <condition>` line plus comments - nothing else.
    """
    path = os.path.join(srcdir, _READY_FILE)
    if not os.path.isfile(path):
        problems.add(path, 0, "", f"missing {_READY_FILE}: the default `ready` condition for every "
                     "file without its own (fix: create it with one `ready <condition>` line)")
        return None
    with open(path, encoding="utf-8") as fh:
        text = fh.read()
    mine, found = _Problems(), []
    for lineno, raw in enumerate(text.splitlines(), 1):
        line = raw.strip()
        if not line or line.startswith("#"):
            continue
        if line.split(None, 1)[0] != "ready":
            mine.add(path, lineno, line, "this file holds one `ready <condition>` line and "
                     "comments only")
            continue
        found.append((lineno, line))
    if len(found) != 1:
        mine.add(path, 0, "", f"expected exactly one `ready` line, found {len(found)}")
    for lineno, line in found[:1]:
        error = dslcheck.condition_error(line.split(None, 1)[1].strip() if " " in line else "")
        if error:
            mine.add(path, lineno, line, f"ready {error} ({_GRAMMAR_FIX})")
    problems.extend(mine)
    if mine:
        return None
    return found[0][1].split(None, 1)[1].strip()


def _load_blocks(srcdir, problems):
    """`_targeting/<block>.dsl` -> {block: {"path", "rules", "text"}} (item 810).

    A block holds target-block rules only - no directive, no include - and every rule must parse
    as one (`engage` / `rest` / `noop`): the engine refuses a block all-or-nothing, so this does too.
    """
    blocks = {}
    directory = os.path.join(srcdir, _TARGETING_DIR)
    if not os.path.isdir(directory):
        return blocks
    for name in sorted(os.listdir(directory)):
        if not name.endswith(".dsl"):
            continue
        path = os.path.join(directory, name)
        block = name[:-len(".dsl")]
        mine = _Problems()
        with open(path, encoding="utf-8") as fh:
            text = fh.read()
        if not re.fullmatch(r"[a-z0-9_]{1,64}", block):
            mine.add(path, 1, name, "a block's file name is its name: [a-z0-9_]{1,64}.dsl")
        lines = []
        for lineno, raw in enumerate(text.splitlines(), 1):
            line = raw.strip()
            if not line:
                continue
            token = line.split(None, 1)[0]
            if token in dslcheck.DIRECTIVES or _INCLUDE_RE.match(raw):
                mine.add(path, lineno, line, "a target block holds rules only - no directive, no "
                         "include (fix: map it from a strategy file with `target <situation> <block>`)")
                continue
            lines.append(line)
        for lineno, bad, error in dslcheck.parse(text, targeting=True):
            mine.add(path, lineno, bad, f"{error} ({_GRAMMAR_FIX})")
        rules = [line for line in lines if not line.startswith("#")]
        if not rules:
            mine.add(path, 1, name, "a target block needs at least one rule")
        problems.extend(mine)
        if not mine:
            blocks[block] = {"path": path, "rules": rules, "text": "\n".join(lines)}
    return blocks


def _load_file(path, problems, srcdir, default_ready=None):
    """One `.dsl` file -> a row, or its refusals appended to `problems` (never a partial row).

    The file's own refusals are collected separately: an earlier file's problem must not stop
    this one from being checked (a duplicate pair after a broken file is still a duplicate).
    """
    mine = _Problems()
    with open(path, encoding="utf-8") as fh:
        text = fh.read()

    # An `include` line becomes a same-line comment marker before the grammar sees the file, so
    # every refusal keeps its own line number; the block is spliced in after the marker below.
    includes, lines = {}, text.splitlines()
    for i, raw in enumerate(lines):
        match = _INCLUDE_RE.match(raw)
        if match:
            args = match.group(2).split()
            marker = " ".join(["# include", match.group(1)] + args)
            includes[marker] = _include_block(srcdir, path, i + 1, raw.strip(), match.group(1), mine, args)
            lines[i] = marker
    text = "\n".join(lines) + "\n"

    directives, errors = dslcheck.parse_document(text)
    for lineno, line, error in errors:
        # `dslcheck` reports a missing required directive with lineno 0 (there is no line to
        # point at); the header is the file's start, so that is where the fix goes.
        mine.add(path, lineno or 1, line, f"{error} ({_ABSENT_FIX if not lineno else _GRAMMAR_FIX})")
    if errors:
        problems.extend(mine)
        return None

    strategy, spec = directives["strategy"], directives["spec"]
    directory = os.path.basename(os.path.dirname(path))
    filename = os.path.basename(path)

    if strategy != directory:
        mine.add(path, _directive_line(text, "strategy"), f"strategy {strategy}",
                 f"directory {directory!r} disagrees with `strategy {strategy}` - the name is "
                 f"what a reviewer reads (fix: move the file under {strategy}/ or change the "
                 f"directive to `strategy {directory}`)")

    match = _FILENAME_RE.match(filename)
    if not match:
        mine.add(path, _directive_line(text, "spec"), f"spec {spec}",
                 f"filename {filename!r} is not <spec>_<slug>.dsl; the leading number must be "
                 f"the `spec` directive (fix: rename it, e.g. {spec}_<slug>.dsl)")
    else:
        file_spec, slug = int(match.group(1)), match.group(2)
        if file_spec != spec:
            mine.add(path, _directive_line(text, "spec"), f"spec {spec}",
                     f"filename says spec {file_spec} but the file says `spec {spec}` (fix: "
                     f"rename it to {spec}_{slug}.dsl, or change the directive to "
                     f"`spec {file_spec}`)")
        if not slug or slug in (".", ".."):
            mine.add(path, _directive_line(text, "spec"), f"spec {spec}",
                     f"filename {filename!r} has an empty slug after the spec (fix: name it "
                     f"{spec}_<what the row is for>.dsl)")

    if spec < 0 or spec > SPEC_MAX:
        mine.add(path, _directive_line(text, "spec"), f"spec {spec}",
                 f"spec must fit `int unsigned` (0..{SPEC_MAX}); 0 is the strategy's \"any\" row")

    comment = directives.get("comment", "")
    for column, value in (("name", strategy), ("comment", comment)):
        if len(value) > MAX_LEN[column]:
            mine.add(path, _directive_line(text,
                                           column if column in dslcheck.DIRECTIVES else "strategy"),
                     f"{column} {value}", f"{column} is {len(value)} characters, the column is "
                     f"varchar({MAX_LEN[column]}) (fix: shorten it)")

    rotation = []
    for line in _rotation_lines(text):
        if not (line in includes and line.split()[2].startswith(_KIT_DIR + "/")):
            rotation.append(line)
        rotation.extend(includes.get(line) or ())
    rules = [line for line in rotation if not line.startswith("#")]
    problems.extend(mine)
    if mine:
        return None

    values = []
    for column in COLUMNS:
        if column == "name":
            values.append(strategy)
        elif column == "spec_id":
            values.append(spec)
        elif column == "comment":
            values.append(comment)
        elif column == "rotation":
            values.append("\n".join(rotation))
        elif column == "ready":
            values.append(directives.get("ready", default_ready))
        elif column in directives:
            values.append(directives[column])
        elif column in NULL_WHEN_ABSENT:
            values.append(None)
        else:
            assert column in ZERO_WHEN_ABSENT, column
            values.append(0)

    targets = sorted((situation, block, lineno)
                     for situation, (lineno, block) in directives.get("target", {}).items())
    return {"path": path, "name": strategy, "spec": spec, "rules": rules,
            "includes": sorted(os.path.normpath(os.path.join(srcdir, marker.split()[2]))
                               for marker in includes),
            "rotation": "\n".join(rotation), "values": values, "targets": targets}


def _insert_statement(values, table=TABLE, columns=COLUMNS):
    names = ", ".join(f"`{c}`" for c in columns)
    literals = ", ".join(sql_literal(v, mode="mysql") for v in values)
    return f"INSERT INTO `{table}`\n  ({names}) VALUES\n({literals});"


def _target_values(row, blocks):
    """The `bot_target_strategies` rows one strategy file maps (item 810), in situation order."""
    return [[row["name"], row["spec"], situation, block, blocks[block]["text"]]
            for situation, block, _lineno in row["targets"]]


def render(rows, srcdir, blocks=None):
    """The whole SQL text - deterministic: sorted by (name, spec_id), no timestamps."""
    out = [
        "-- Generated by contrib/bots/rotation-dsl/compile_dsl.py from "
        f"{_repo_rel(srcdir).rstrip('/')}/ - do not edit this file; edit the .dsl and recompile.",
        "-- One DELETE + INSERT per (name, spec_id), ordered by (name, spec_id): "
        f"{len(rows)} row(s).",
        "-- A rotation keeps the file's comments: its reader treats `#` as a comment, so a note "
        "next to a rule survives in the DB.",
        "SET NAMES utf8mb4;",
    ]
    for row in rows:
        out.append("")
        out.append(f"-- {_repo_rel(row['path'])} ({len(row['rules'])} rules)")
        out.append(f"DELETE FROM `{TABLE}` WHERE `name` = {sql_literal(row['name'], mode='mysql')} "
                   f"AND `spec_id` = {row['spec']};")
        out.append(_insert_statement(row["values"]))
        # Item 810: the file's target mappings - every row of (name, spec) is replaced, so a
        # mapping dropped from the file is dropped from the table too.
        out.append(f"DELETE FROM `{TARGET_TABLE}` WHERE `strategy` = {sql_literal(row['name'], mode='mysql')} "
                   f"AND `spec_id` = {row['spec']};")
        for values in _target_values(row, blocks or {}):
            out.append(_insert_statement(values, TARGET_TABLE, TARGET_COLUMNS))
    return "\n".join(out) + "\n"


def _parse_insert_values(statement):
    """The emitted INSERT -> its VALUES as Python values: a genuine re-read of the SQL text.

    Inverse of the `mysql`-mode literal this tool emits; anything it cannot read raises ValueError,
    which `--check` turns into a refusal rather than a green verdict.
    """
    i = statement.index("VALUES")
    i = statement.index("(", i) + 1
    values, n = [], len(statement)
    while True:
        while i < n and statement[i] in " \n\t,":
            i += 1
        if i >= n or statement[i] == ")":
            break
        if statement[i] == "'":
            i += 1
            buf = []
            while i < n and statement[i] != "'":
                if statement[i] == "\\":
                    if i + 1 >= n:
                        raise ValueError("dangling backslash in a string literal")
                    escape = statement[i + 1]
                    buf.append({"n": "\n", "r": "\r", "t": "\t", "0": "\0",
                                "\\": "\\", "'": "'"}.get(escape, escape))
                    i += 2
                else:
                    buf.append(statement[i])
                    i += 1
            if i >= n:
                raise ValueError("unterminated string literal")
            i += 1
            values.append("".join(buf))
        else:
            j = i
            while j < n and statement[j] not in ",)":
                j += 1
            token = statement[i:j].strip()
            if token == "NULL":
                values.append(None)
            elif re.fullmatch(r"-?\d+", token):
                values.append(int(token))
            else:
                raise ValueError(f"unreadable value {token!r}")
            i = j
    return values


def self_check(rows, sql, blocks=None):
    """Verify the emitted text on its own - no MySQL, no `--out` needed.

    Three things the diff against `--out` cannot see: the rows do not collide, every emitted
    rotation re-parses under the grammar, and the SQL round-trips (the literals read back equal
    the file's own rules, character for character).
    """
    problems = []
    seen = {}
    for row in rows:
        key = (row["name"], row["spec"])
        if key in seen:
            problems.append(f"row {key} emitted twice ({_rel(seen[key])} and {_rel(row['path'])})")
        seen[key] = row["path"]

    # The statements are taken from the rendered text (each row's INSERT is its three lines:
    # `INSERT INTO` + the column list + the values), not re-rendered from the row dicts - the
    # check reads the artifact, which is what the server will be handed.
    lines = sql.splitlines()
    statements = ["\n".join(lines[i:i + 3]) for i, line in enumerate(lines)
                  if line.startswith(f"INSERT INTO `{TABLE}`")]
    targets = ["\n".join(lines[i:i + 3]) for i, line in enumerate(lines)
               if line.startswith(f"INSERT INTO `{TARGET_TABLE}`")]
    expected = [values for row in rows for values in _target_values(row, blocks or {})]
    if len(targets) != len(expected):
        problems.append(f"the rendered SQL carries {len(targets)} {TARGET_TABLE} INSERT(s) for "
                        f"{len(expected)} mapping(s)")
    for want, statement in zip(expected, targets):
        try:
            got = _parse_insert_values(statement)
        except ValueError as exc:
            problems.append(f"{TARGET_TABLE} {want[:3]}: the emitted INSERT does not read back: {exc}")
            continue
        if got != want:
            problems.append(f"{TARGET_TABLE} {want[:3]}: the emitted INSERT reads back as {got!r}")
            continue
        for lineno, line, error in dslcheck.parse(got[-1], targeting=True):
            problems.append(f"{TARGET_TABLE} {want[:3]}: block line {lineno} does not parse: {error}")
    if len(statements) != len(rows):
        problems.append(f"the rendered SQL carries {len(statements)} INSERT statement(s) "
                        f"for {len(rows)} row(s)")

    for row, statement in zip(rows, statements):
        try:
            values = _parse_insert_values(statement)
        except ValueError as exc:
            problems.append(f"{_rel(row['path'])}: the emitted INSERT does not read back: {exc}")
            continue
        if values != row["values"]:
            problems.append(f"{_rel(row['path'])}: the emitted INSERT reads back as {values!r}, "
                            f"not {row['values']!r}")
            continue
        ready = values[COLUMNS.index("ready")]
        error = "is empty" if not ready else dslcheck.condition_error(ready)
        if error:
            problems.append(f"{_rel(row['path'])}: the row's ready value {ready!r} {error}")
        rotation = values[-1]
        readback = [line for line in rotation.splitlines()
                    if line.strip() and not line.strip().startswith("#")]
        if readback != row["rules"]:
            problems.append(f"{_rel(row['path'])}: rotation readback {readback!r} != the file's "
                            f"rules {row['rules']!r}")
        bad = dslcheck.parse(rotation)
        for lineno, line, error in bad:
            problems.append(f"{_rel(row['path'])}: rotation line {lineno} does not parse: {error}")
    return problems


# The one migration that writes both tables - their schema and every row - regenerated in place by
# `--migration`. The updater re-applies a migration whose content changed, so the next boot of any
# database (fresh, or one that applied an earlier version) leaves exactly the current source.
GENERATED_SUFFIX = "_characters_bot_rotation_generated.sql"

# The tables' DDL, in the column order of `COLUMNS` / `TARGET_COLUMNS` and the engine's SELECT.
DDL = {
    TABLE: """CREATE TABLE `bot_rotation_strategies` (
  `name` varchar(32) NOT NULL,
  `spec_id` int unsigned NOT NULL DEFAULT 0,
  `comment` varchar(255) NOT NULL,
  `threat_ceiling` float DEFAULT NULL,
  `threat_ceiling_aoe` float DEFAULT NULL,
  `hold_tank_swing` tinyint unsigned NOT NULL DEFAULT 0,
  `wait_for_attack_ms` int DEFAULT NULL,
  `out_of_melee_rotation` tinyint unsigned NOT NULL DEFAULT 0,
  `posture` varchar(8) DEFAULT NULL,
  `posture_from` int unsigned DEFAULT NULL,
  `melee_while_aura` int unsigned DEFAULT NULL,
  `boss_melee_from` int unsigned DEFAULT NULL,
  `ready` text,
  `rotation` mediumtext NOT NULL,
  PRIMARY KEY (`name`,`spec_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4""",
    TARGET_TABLE: """CREATE TABLE `bot_target_strategies` (
  `strategy` varchar(32) NOT NULL,
  `spec_id` int unsigned NOT NULL DEFAULT 0,
  `situation` varchar(32) NOT NULL,
  `block` varchar(64) NOT NULL,
  `rules` mediumtext NOT NULL,
  PRIMARY KEY (`strategy`,`spec_id`,`situation`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4""",
}

# A statement that writes one of the two tables (schema or rows), anywhere on a line.
_WRITE_RE = re.compile(r"\b(?:DELETE\s+FROM|INSERT\s+INTO|REPLACE\s+INTO|UPDATE|TRUNCATE(?:\s+TABLE)?|"
                       r"ALTER\s+TABLE|DROP\s+TABLE(?:\s+IF\s+EXISTS)?|CREATE\s+TABLE(?:\s+IF\s+NOT\s+EXISTS)?)"
                       rf"\s+`?({TABLE}|{TARGET_TABLE})`?(?![\w])", re.I)
_COLUMNS_RE = re.compile(r"^\s*\(([^)]*)\) VALUES$")


def _insert_columns(line):
    """`  (`a`, `b`) VALUES` -> ("a", "b")."""
    match = _COLUMNS_RE.match(line)
    if not match:
        raise ValueError(f"unreadable column list {line!r}")
    return tuple(c.strip().strip("`") for c in match.group(1).split(","))


def render_generated(rows, srcdir, blocks):
    """The generated migration: both tables dropped and created, then every row, sorted by
    (name, spec_id). No counts or timestamps in the header, so an edit of one row changes only that
    row's lines and two branches' edits of different rows merge cleanly."""
    out = [
        "-- Generated by contrib/bots/rotation-dsl/compile_dsl.py --migration from "
        f"{_repo_rel(srcdir).rstrip('/')}/ - do not edit this file; edit the .dsl and regenerate.",
        f"-- The whole of `{TABLE}` and `{TARGET_TABLE}`, schema and rows: the updater re-applies this file",
        "-- whenever it changes, and the result is the current source on any database.",
        "-- A rotation keeps the file's comments: its reader treats `#` as a comment.",
        "SET NAMES utf8mb4;",
        "",
        f"DROP TABLE IF EXISTS `{TABLE}`;",
        DDL[TABLE] + ";",
        "",
        f"DROP TABLE IF EXISTS `{TARGET_TABLE}`;",
        DDL[TARGET_TABLE] + ";",
    ]
    for row in rows:
        out.append("")
        out.append(f"-- {_repo_rel(row['path'])}")
        out.append(_insert_statement(row["values"]))
        for values in _target_values(row, blocks or {}):
            out.append(_insert_statement(values, TARGET_TABLE, TARGET_COLUMNS))
    return "\n".join(out) + "\n"


def generated_rows(text):
    """The rows a generated migration inserts -> {(name, spec): (values, [target values, ...])}."""
    found = {}
    lines = text.splitlines()
    for i, line in enumerate(lines):
        if line.startswith(f"INSERT INTO `{TABLE}`"):
            columns = _insert_columns(lines[i + 1])
            values = _parse_insert_values("\n".join(lines[i:i + 3]))
            named = dict(zip(columns, values))
            found[(named["name"], named["spec_id"])] = ([named.get(c) for c in COLUMNS], [])
        elif line.startswith(f"INSERT INTO `{TARGET_TABLE}`"):
            columns = _insert_columns(lines[i + 1])
            values = _parse_insert_values("\n".join(lines[i:i + 3]))
            key = (values[columns.index("strategy")], values[columns.index("spec_id")])
            if key not in found:
                raise ValueError(f"line {i + 1}: a {TARGET_TABLE} INSERT for {key} before its "
                                 f"{TABLE} row")
            found[key][1].append(values)
    return found


def generated_files(migdir):
    return sorted(name for name in os.listdir(migdir) if name.endswith(GENERATED_SUFFIX))


def other_writers(migdir, keep):
    """Every line of another migration that writes one of the two tables -> [(file, lineno, text)].

    The generated migration is the tables' only writer: a row another file writes is either
    overwritten by it or, in a file that sorts after it, left out of `--verify-migrations`' verdict."""
    hits = []
    for name in sorted(os.listdir(migdir)):
        if not name.endswith(".sql") or name == keep:
            continue
        with open(os.path.join(migdir, name), encoding="utf-8") as fh:
            text = fh.read()
        if TABLE not in text and TARGET_TABLE not in text:
            continue
        for lineno, line in enumerate(text.splitlines(), 1):
            code = line.split("--", 1)[0] if line.lstrip().startswith("--") else line
            if _WRITE_RE.search(code):
                hits.append((name, lineno, line.strip()[:120]))
    return hits


def stale_rows(rows, blocks, text):
    """The compiled rows the generated migration does not carry -> [(row or None, key, why)]."""
    carried = generated_rows(text)
    stale = []
    for row in rows:
        key = (row["name"], row["spec"])
        if key not in carried:
            stale.append((row, key, "the generated migration has no row for it"))
            continue
        values, targets = carried[key]
        columns = [c for c, got, want in zip(COLUMNS, values, row["values"]) if got != want]
        if columns:
            stale.append((row, key, f"the generated migration differs in {', '.join(columns)}"))
        elif targets != _target_values(row, blocks):
            stale.append((row, key, f"the generated migration's {TARGET_TABLE} rows differ from the "
                                    f"file's target mappings"))
    compiled = {(row["name"], row["spec"]) for row in rows}
    stale += [(None, key, "the generated migration writes the row and no source file is left for it")
              for key in sorted(carried) if key not in compiled]
    return stale


def compile_tree(srcdir):
    """Load and validate every file under `srcdir` -> (rows sorted by (name, spec), blocks, problems)."""
    problems = _Problems()
    paths = sorted(os.path.join(root, name)
                   for root, _dirs, files in os.walk(srcdir)
                   if not os.path.relpath(root, srcdir).startswith(_SHARED_PREFIX)
                   for name in files if name.endswith(".dsl"))
    if not paths:
        problems.add(srcdir, 0, "", "no .dsl files - nothing to compile")
        return [], {}, problems

    blocks = _load_blocks(srcdir, problems)
    default_ready = _load_ready_default(srcdir, problems)
    rows, seen = [], {}
    for path in paths:
        row = _load_file(path, problems, srcdir, default_ready)
        if row is None:
            continue
        key = (row["name"], row["spec"])
        if key in seen:
            problems.add(path, _directive_line(open(path, encoding="utf-8").read(), "spec"),
                         f"spec {row['spec']}",
                         f"row ({row['name']}, {row['spec']}) is already claimed by "
                         f"{_rel(seen[key])} (fix: one file per (strategy, spec) - delete one of "
                         f"them, or give this one a different spec)")
            continue
        seen[key] = path
        for situation, block, lineno in row["targets"]:
            if block not in blocks:
                problems.add(path, lineno, f"target {situation} {block}",
                             f"no block {block!r} in {_TARGETING_DIR}/ (fix: add "
                             f"{_TARGETING_DIR}/{block}.dsl or map an existing block: "
                             f"{sorted(blocks)})")
        rows.append(row)
    rows.sort(key=lambda row: (row["name"], row["spec"]))
    return rows, blocks, problems


_MIGRATION_FIX = ("fix: `python3 contrib/bots/rotation-dsl/compile_dsl.py --migration` regenerates the one "
                  f"`<id>{GENERATED_SUFFIX}` in place; commit it with the .dsl")


def _migration_mode(args, rows, blocks, srcdir):
    """`--migration [FILE]` and `--verify-migrations`: the generated migration against the source."""
    migdir = os.path.abspath(args.migrations)
    existing = generated_files(migdir)
    if len(existing) > 1:
        print(f"migrations: {len(existing)} files end in {GENERATED_SUFFIX} ({', '.join(existing)}) - "
              f"one file writes the rotation tables; delete the one that is not on the branch's base")
        return 1
    sql = render_generated(rows, srcdir, blocks)

    if args.verify_migrations:
        if not existing:
            print(f"stale: no {GENERATED_SUFFIX} migration in {_rel(migdir)} - allocate one id "
                  f"(`tools/sql-migration/wow-sql-migration next --slug bot_rotation_generated` in the root "
                  f"repo), then `compile_dsl.py --migration <that file>`")
            return 1
        name = existing[0]
        with open(os.path.join(migdir, name), encoding="utf-8") as fh:
            text = fh.read()
        bad = 0
        try:
            stale = stale_rows(rows, blocks, text)
        except ValueError as exc:
            print(f"migrations: {name}: {exc}")
            return 1
        for row, (key_name, spec), why in stale:
            sources = ([_repo_rel(row["path"])] + [_repo_rel(p) for p in row["includes"]]) if row else []
            print(f"stale: {key_name} {spec}: {', '.join(sources) or name} - {why}")
        bad += len(stale)
        if not stale and text != sql:
            print(f"stale: {name}: differs from the compiler's output outside the rows (header, DDL or order)")
            bad += 1
        for file, lineno, line in other_writers(migdir, name):
            print(f"stale: {file}:{lineno}: writes a rotation table beside {name}: {line}")
            bad += 1
        if bad:
            print(f"rotation migrations: {bad} difference(s) from {_SOURCE_DIR}/ - {_MIGRATION_FIX}")
            return 1
        print(f"rotation migrations: {name} carries all {len(rows)} row(s) of the source ({_rel(migdir)})")
        return 0

    if args.migration:
        target = os.path.abspath(args.migration)
        if os.path.dirname(target) != migdir or not target.endswith(GENERATED_SUFFIX):
            sys.exit(f"--migration {_rel(target)}: the rotation tables are written by one file, "
                     f"{_rel(migdir)}/<id>{GENERATED_SUFFIX}; "
                     + (f"run `--migration` alone to regenerate {existing[0]}" if existing else
                        "allocate its id with `wow-sql-migration next --slug bot_rotation_generated`"))
        if existing and os.path.basename(target) != existing[0]:
            sys.exit(f"--migration {_rel(target)}: {existing[0]} already writes the rotation tables; "
                     f"run `--migration` alone to regenerate it in place")
    elif existing:
        target = os.path.join(migdir, existing[0])
    else:
        sys.exit(f"--migration: no {GENERATED_SUFFIX} file in {_rel(migdir)}; allocate its id with "
                 f"`wow-sql-migration next --slug bot_rotation_generated`, then `--migration <that file>`")
    check_problems = self_check(rows, sql, blocks)
    if check_problems:
        for problem in check_problems:
            print(f"check: {problem}")
        return 1
    before = open(target, encoding="utf-8").read() if os.path.exists(target) else None
    if before == sql:
        print(f"--migration: {_rel(target)} already carries the source ({len(rows)} row(s))")
    else:
        if before is not None:
            try:
                for row, (key_name, spec), why in stale_rows(rows, blocks, before):
                    print(f"  {key_name} {spec}: {_rel(row['path']) if row else 'deleted (no source)'} - {why}")
            except ValueError:
                pass
        atomic_write(target, sql, newline="\n")
        print(f"wrote {_rel(target)} ({len(rows)} row(s))")
    writers = other_writers(migdir, os.path.basename(target))
    for file, lineno, line in writers:
        print(f"stale: {file}:{lineno}: writes a rotation table beside {os.path.basename(target)}: {line}")
    return 1 if writers else 0


def main(argv=None):
    ap = parser(
        prog="compile_dsl.py",
        description="Compile contrib/bots/rotations/**/*.dsl into bot_rotation_strategies rows (SQL). "
                    "Reports by default; --migration regenerates the one generated migration in place, "
                    "--verify-migrations checks it carries the source.")
    ap.add_argument("--dir", default=os.path.join(_REPO, _SOURCE_DIR),
                    help=f"the DSL tree (default: <tree>/{_SOURCE_DIR})")
    ap.add_argument("--migrations", default=os.path.join(_REPO, _MIGRATIONS_DIR),
                    help=f"the characters migrations (default: <tree>/{_MIGRATIONS_DIR})")
    mode = ap.add_mutually_exclusive_group()
    mode.add_argument("--migration", metavar="FILE", nargs="?", const="",
                      help=f"regenerate the one <id>{GENERATED_SUFFIX} in place (FILE only to create it "
                           "under a freshly allocated id)")
    mode.add_argument("--verify-migrations", action="store_true",
                      help="non-zero when the generated migration differs from the source or another "
                           "migration writes the rotation tables")
    mode.add_argument("--check-spells", action="store_true",
                      help="DB2 checks over the literal spell ids (exists, class/spec, empower stage; "
                           "spellcheck.py); needs dev-tools/wowdb2 and the DB2 files, no database")
    ap.add_argument("--out", help="the whole table's SQL, for --write/--check")
    ap.add_argument("--write", action="store_true", help="write --out (default: report only)")
    ap.add_argument("--check", action="store_true",
                    help="compile to a temp file and diff it against --out; non-zero on any "
                         "difference, and re-read the emitted SQL (no MySQL)")
    ap.add_argument("--quiet", action="store_true", help="only refuse/diff output, one summary line")
    args = ap.parse_args(argv)
    migrating = args.migration is not None or args.verify_migrations

    if args.check and args.write:
        sys.exit("--check never writes --out; drop --write (or run --write, then --check)")
    if (args.check or args.write) and not args.out:
        sys.exit("--write/--check need --out FILE (the migration is written with --migration)")
    if (args.check or args.write) and migrating:
        sys.exit("--write/--check and --migration/--verify-migrations are separate runs")

    srcdir = os.path.abspath(args.dir)
    if not os.path.isdir(srcdir):
        sys.exit(f"no such directory: {_rel(srcdir)} (the DSL tree is {_SOURCE_DIR}/)")
    if args.check_spells:
        import spellcheck
        return spellcheck.run(srcdir, show_all=not args.quiet)

    rows, blocks, problems = compile_tree(srcdir)
    if problems:
        problems.print()
        print(f"{len(problems)} refusal(s) - nothing written, "
              f"{len(rows)} row(s) would have been emitted")
        return 1

    if migrating:
        return _migration_mode(args, rows, blocks, srcdir)
    sql = render(rows, srcdir, blocks)
    check_problems = self_check(rows, sql, blocks) if args.check else []
    if check_problems:
        for problem in check_problems:
            print(f"check: {problem}")
        return 1

    if not args.quiet:
        print(f"dir   : {_rel(srcdir)}/")
        for row in rows:
            print(f"  {row['name']} {row['spec']}: {len(row['rules'])} rules  "
                  f"{_rel(row['path'])}"
                  + "".join(f"  target {situation}={block}" for situation, block, _n in row["targets"]))
        for name, block in sorted(blocks.items()):
            print(f"  block {name}: {len(block['rules'])} rules  {_rel(block['path'])}")
        empty = [row for row in rows if not row["rules"]]
        if empty:
            # Not a refusal: a spec-0 row carries a strategy's *policy* and no rotation, and a
            # zero-rule row must **not** stop the resolution walk - it contributes the policy and
            # the rotation comes from the next step of the fallback, so a spec the strategy does not
            # cover still plays instead of a bot that casts nothing.
            print(f"note  : {len(empty)} row(s) have an empty rotation (policy-only: the rotation "
                  f"resolution keeps walking past them): "
                  + ", ".join(f"{row['name']} {row['spec']}" for row in empty))

    if not args.out:
        return 0
    out = os.path.abspath(args.out)
    if args.check:
        # Emit to a real temporary file first: the diff is over the bytes on disk, not over a
        # string in memory, so an encoding/write problem cannot hide behind a green verdict.
        handle, tmp = tempfile.mkstemp(prefix="rotation-dsl-", suffix=".sql")
        try:
            with os.fdopen(handle, "w", encoding="utf-8", newline="\n") as fh:
                fh.write(sql)
            with open(tmp, "rb") as fh:
                new = fh.read()
            if os.path.exists(out):
                with open(out, "rb") as fh:
                    current = fh.read()
                if current != new:
                    diff = list(difflib.unified_diff(
                        current.decode("utf-8", "replace").splitlines(),
                        sql.splitlines(),
                        fromfile=f"{_rel(out)} (on disk)", tofile="compiled now", lineterm=""))
                    for line in diff[:30]:
                        print(line)
                    if len(diff) > 30:
                        print(f"... {len(diff) - 30} more diff line(s)")
                    print(f"check: {_rel(out)} is STALE ({len(current)} bytes on disk, "
                          f"{len(new)} compiled) - run with --write")
                    return 1
                print(f"check: {_rel(out)} is up to date ({len(rows)} row(s), self-checked)")
            else:
                print(f"check: {_rel(out)} does not exist yet - nothing stale; "
                      f"run --write to create it ({len(rows)} row(s))")
            return 0
        finally:
            os.unlink(tmp)

    if args.write:
        atomic_write(out, sql, newline="\n")
        print(f"wrote {_rel(out)} ({len(rows)} row(s))")
    else:
        print(f"out   : {_rel(out)} not written (report only - pass --write)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
