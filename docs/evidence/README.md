# docs/evidence/ - the conventions for an evidence set

Each directory here is one evidence set. The tree keeps the **conclusion and its inputs**: the
`EVIDENCE.md` (the finding, the arm-by-arm numbers, what was *not* run and why), the recipe
(`*.sh`, `*.watch`, `*.conf`, `*.lua`, `*.sql`, `*.toc` fixtures, curated `*.txt` key-line excerpts -
each roughly 10 KB or smaller).

Raw windows do **not** live in the tree. Every `*.log` and `*.png` that a set produced is archived
outside git, at its `docs/evidence/...` relative path under `stacks/evidence-archive-<date>/`, or -
when a slice archive already held the byte-identical file - in that slice's own `stacks/*-logs-*/`
directory. Each set that gave up a window carries a sibling `RAW-WINDOWS.md` mapping the name the
`EVIDENCE.md` uses to the archived path, its md5, its line count and its size; the archived copy is
cited by **path + md5**, never re-committed.

A new evidence landing MUST NOT commit a raw window into the tree: land the `EVIDENCE.md`, the
recipe, the numbers and the fixtures, and archive the raw `*.log`s / `*.png`s outside it.

That is enforced, not just written: `./framework/work.sh integrate` refuses a replay whose branch ADDS
a window at **any** `docs/evidence/` path component (`framework/lib/guards.mjs:annotateTreeAdds`, trap
`evidence-raw-window-R`), naming the file and the remedy. A landing that adds conclusions, recipes or a
`RAW-WINDOWS.md` passes.

**Paths here are relative to THIS repository's root.** A slice's worktree root *is* the tree, so a set
goes in `docs/evidence/<set>/` - never `trinitycore/docs/evidence/<set>/`, which lands a second
`trinitycore/` directory *inside* the tree (2026-10-03: item 334's `BATCH5.md` and three PNGs, 3.7 MB
of windows, and the guard did not see them because it was anchored at `docs/evidence/`). And no landing
may add a **top-level** entry to the tree at all: its top level is upstream's plus `docs/`, and anything
else is an evidence stray (2026-10-08, item 373: `MBI-SHOTS/`, `MBI-ARTEFACTS/`, `evidence/`,
`evidence-keyparens/`, `evidence-xfreeinput/`, `verify-evidence/` and a dozen root notes, ~500 KB, had
accumulated that way). Both are refused now - `annotateTreeAdds`, traps `evidence-raw-window-R` and
`evidence-tree-top-R` - and `framework work.sh integration` reports what is already committed
(`topStrays`).

The convention exists because of a measured cost: in the retired patch series the 0255/0256 pair was
the single largest add-then-remove in the whole series - 0255 committed **72 747 lines** of evidence
`.log`s into `docs/evidence/` and 0256 deleted them again
(`docs/history/framework-log.md`, 2026-09-30). Item 302 moved the 11.19 MB of raw windows that had
accumulated here out of the tree, leaving the conclusions in place, and item 371 moved the 226 windows
(183 MB) the corpus still carried. Item 373 (2026-10-08) collected the strays that had never reached
this directory at all - the ones listed above - and closed the class with the two refusals.
