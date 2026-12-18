# i1883a: offline tests for bot changes (item 1883, child of 1869)

## Running the Catch2 tests (the `tests` target) in a slice builder

`./dev-loop.sh --stack <slice>` configures with `BUILD_TESTING=0` and the builder has no Catch2 package, so the
`tests` target is not built there. `tests/run-offline-tests.sh` builds every `tests/**/*.cpp` against the
single-header Catch2 amalgamation and links them with the worldserver's own link line (the worldserver objects
replaced by the test objects), so the tests see the real `libgame.a`. The game target's precompiled-header content
is force-included, as the real `tests` target gets it through `game`.

```
# once per slice: Catch2 v3.5.3 `extras/catch_amalgamated.{hpp,cpp}` and a one-line catch2/catch_all.hpp shim
mkdir -p stacks/active/<slice>/build/ut/catch2
cp <Catch2 v3.5.3>/extras/catch_amalgamated.* stacks/active/<slice>/build/ut/
echo '#include "catch_amalgamated.hpp"' > stacks/active/<slice>/build/ut/catch2/catch_all.hpp
# after ./dev-loop.sh --stack <slice> (libgame.a current):
docker exec -u $(id -u):$(id -g) -e HOME=/tmp wow-<slice>-builder bash /src/tests/run-offline-tests.sh /build/ut ["[BotRotationDsl]"]
```
The first run compiles every test file (about 1 min on 24 cores); a re-run recompiles the changed ones (about 10 s).
Extra arguments go to the Catch2 binary (`-l` lists, a tag selects). The binary is `build/ut/tests`.
`tests/CMakeLists.txt` also defines `BOT_ROTATIONS_DIR`, so a `BUILD_TESTING=1` configure builds the same tests.

Result: `offline-tests.txt` - `All tests passed (3499 assertions in 228 test cases)` (the existing tests and the new ones).

## New tests
- `tests/game/BotRotationDslFiles.cpp` (`[BotRotationDsl]`): every `.dsl` under `contrib/bots/rotations/` through
  `BotRotationDsl::Parse` (94 strategy rows, 16 shared blocks, 6 target blocks in Targeting mode; `_templates` and
  `_fixtures` skipped as the compiler skips them). Hermetic: the source path is the compile definition
  `BOT_ROTATIONS_DIR` (the tree's own `contrib/bots/rotations`, mounted at `/src`), not the working directory.
  It splices `include` lines and strips header directives as `compile_dsl.py` does and parses each row's `ready`
  condition as `when <cond> -> noop`. Spell data is not loaded offline, so the parser's `empower` stage lookup
  cannot answer: those 2 rules are counted apart (the DB2 check below covers them). A garbage rule appended to
  `_shared/recovery.dsl` made the test fail on `_shared/recovery.dsl: line 48: unknown symbol 'bogus_gate'` and
  every row that includes it.
- `tests/game/BotQuestGuideParse.cpp` (`[BotQuestGuide]`): `ParseBotIdList`, `ParseBotFastForwardDest`,
  `ParseGuideAction`, `BotGuideRoute::IndexOfOrder`, `NextStepsFitLevel`, `BotTravelMgr::SameTarget`.
  Behavior-neutral extraction: `ParseIdList`/`ParseFastForwardDest` (anonymous namespace of `BotQuestMgr.cpp`) became
  `ParseBotIdList`/`ParseBotFastForwardDest` declared in `BotQuestMgr.h`; `ParseAction` (anonymous namespace of
  `BotGuideMgr.cpp`) became `ParseGuideAction` declared in `BotGuideMgr.h`. Bodies unchanged.

## DB2 spell check
`contrib/bots/rotation-dsl/spellcheck.py` (also `compile_dsl.py --check-spells`; `--quiet` hides the no-owner list).
It reads DB2 through `dev-tools/wowdb2` (found above the tree or in the repository the worktree belongs to; the DB2
files from `data/dbc/enUS`), no network or database. Checks: every literal spell id exists in `SpellName`; a spell the
bot casts (`cast`/`cast_at` id, `knows`/`ready`/`affordable`) belongs to the file's class (class skill lines,
`SkillLineAbility.ClassMask`, `SpecializationSpells`, mastery, class trait trees, `SpellLearnSpell`) and spec
(`other-spec`: only another spec of the class owns it); `empower R` fits the spell's `SpellEmpowerStage` count.
Exit 1 on an `exists`, `empower`, `other-class` or `other-spec` finding.

Findings on the current rotations (`spellcheck-findings.txt`, rotations not changed in this run):
`9482 literal spell id(s), 7534 class-checked; findings: exists 2, no-owner 216, other-spec 17`;
no `empower` and no `other-class` finding (every `empower R` fits: 359073 has 3 stages).
- `exists` (2): `voidspark/265_affliction.dsl:49` 316099, `voidspark/269_windwalker.dsl:32` 152173 - no `SpellName` row.
- `other-spec` (17): e.g. `native/256_discipline.dsl:15` and `native/257_holy.dsl:21` use 15487 (Silence, Shadow only);
  `voidspark/261_subtlety.dsl:38` 703 (Garrote, Assassination); `voidspark/66_protection.dsl:38` 498 (Divine Protection,
  Holy); `voidspark/70_retribution.dsl:44` 275773 (Judgment, Holy/Protection).
- `no-owner` (216 lines, 153 spells; info only): the spell exists but no class skill line, specialization, mastery or
  talent in the DB2 files owns it (talent entries whose node is missing from `TraitNodeXTraitNodeEntry`, trigger and
  hidden spells), e.g. `_shared/leaving_death_knight.dsl:9` 108194, `native/105_restoration.dsl:120` 106785.

## No game behavior change
`Debug.startup.rotation_manager` of the slice's runs 1 (base), 2 and 3 (this change):
`{"strategies":2,"spec_rotations":92,"steps":2760,"class_defaults":13,"dsl_rotations":92,"dsl_rules":3709,"refused":0,"default_strategy":"native"}`
(identical in all three).
