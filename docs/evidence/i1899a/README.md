# Item 1899: the rotation spell findings of `compile_dsl.py --check-spells` (slice i1899a)

Base `bots` e8c63bb90b. Branch `slice/i1899a`: b95aa0323b (the .dsl edits and the regenerated
`2026_12_18_01_characters_bot_rotation_generated.sql`), d1be080a79 (`dslcheck.py --check-engine` runs the spell check),
then this evidence.

## Findings and decisions

Base run: `compile_dsl.py --check-spells` = `exists 2`, `other-spec 17`, `no-owner 216`. Sources: DB2 through
`dev-tools/wowdb2` - `SpellName`, `SpecializationSpells`, `SkillLineAbility`, and the trait trees (`TraitNode` with its
`TraitNodeGroup` conditions, whose `SpecSetID` names the specs that see the node). `diag.py` prints those rows for a
spell (`python3 -I diag.py <id>...`). No finding was a talent the check does not model: none of the other-spec spells
has a `TraitNodeEntry` in any tree, so spellcheck.py needed no new source.

| file:line (base) | spell | decision | source |
|---|---|---|---|
| native/256_discipline.dsl:15 | 15487 Silence | rule removed (Discipline has no interrupt) | SpecializationSpells: spec 258 (Shadow) only; no trait node |
| native/257_holy.dsl:21 | 15487 Silence | rule removed (Holy has no interrupt) | same |
| voidspark/256_discipline.dsl:54 | 15487 Silence | rule removed | same |
| voidspark/256_discipline.dsl:38 | 15286 Vampiric Embrace | rule removed | SpecializationSpells: spec 258 only; no trait node |
| voidspark/257_holy.dsl:62 | 15286 Vampiric Embrace | rule removed | same |
| voidspark/261_subtlety.dsl:38 | 703 Garrote | rule removed (Cheap Shot stays the stealth opener) | SpecializationSpells: spec 259 (Assassination) only; Subtlety's spec spells carry no bleed |
| voidspark/261_subtlety.dsl:70 | 1943 Rupture | rule removed | SpecializationSpells: spec 259 only |
| voidspark/265_affliction.dsl:49 | 316099 Unstable Affliction | id fixed to 1259790 in the Summon Darkglare gate | 316099 has no SpellName row; 1259790 Unstable Affliction is the Affliction talent (TraitNode 109862, SpecSet 265), the id native/265_affliction.dsl casts |
| voidspark/269_windwalker.dsl:32 | 152173 Serenity | the always-true `not knows(152173)` term removed from the Storm, Earth, and Fire gate | no SpellName row and no other spell named Serenity |
| voidspark/577_havoc.dsl:46 | 204596 Sigil of Flame | rule removed | SpecializationSpells: spec 581 (Vengeance) only; SkillLineAbility skill 1848 (Vengeance); no Sigil of Flame id in Havoc's spec spells or trees |
| voidspark/577_havoc.dsl:48 | 204596 Sigil of Flame | rule removed | same |
| voidspark/65_holy.dsl:48 | 384376 Avenging Wrath | rule removed; :50 (cast 31884) keeps only its 31884 branch | 384376: SpecializationSpells of 66 and 70; 31884 is Holy's talent (TraitNode 81584, SpecSet 65) |
| voidspark/65_holy.dsl:50 | 384376 Avenging Wrath (gate) | the 384376 alternative removed from the gate | same |
| voidspark/66_protection.dsl:38 | 498 Divine Protection | rule removed (Ardent Defender 31850 at :34 is Protection's) | SpecializationSpells: spec 65 (Holy) only |
| voidspark/70_retribution.dsl:36 | 498 Divine Protection (gate) | the 498 alternative and `has_aura(498)` removed; casts Retribution's 403876 | 403876: SpecializationSpells spec 70; 498: spec 65 only |
| voidspark/70_retribution.dsl:38 | 498 Divine Protection | rule removed | same |
| voidspark/70_retribution.dsl:44 | 275773 Judgment (gate) | the 275773 alternative removed (315867, then 20271) | 275773: SpecializationSpells spec 65, overrides 20271 |
| voidspark/70_retribution.dsl:46 | 275773 Judgment | rule removed | same |
| voidspark/70_retribution.dsl:48 | 275773 Judgment (gate) | the 275773 alternative removed; casts 20271 | same |

Every removed rule or term is gated on `knows(<id>)` of a spell the spec has no `SpecializationSpells` row, skill line
or talent for, so it could not fire; the rewritten gates keep their other alternatives in the same order. The
compiled rows drop 13 rules (`rotation_manager` startup: `dsl_rules` 3709 base -> 3696, `refused` 0).

After: `compile_dsl.py --check-spells` -> `check-spells: 9388 literal spell id(s), 7451 class-checked; findings: no-owner 216`.

## Gate

`dslcheck.py --check-engine` (which `tools/tests/rotation-dsl-tree.py` runs) now also runs the spell check when
`dev-tools/wowdb2` and its DB2 data are reachable, and fails on an `exists`, `empower`, `other-class` or `other-spec`
finding; without the data it prints `check-spells: skipped - no DB2 data reachable` and the engine comparison alone
decides. `compile_dsl.py` has no `--check-engine`; the existing hook calls `dslcheck.py --check-engine`, so that is
where the spell check is wired. Negative test: putting 316099 back into voidspark/265_affliction.dsl made
`SRC=<tree> python3 tools/tests/rotation-dsl-tree.py` print `voidspark/265_affliction.dsl:49: exists 316099: no
SpellName row` and `FAIL  dslcheck.py --check-engine` (exit 1).

## Checks

- `SRC=<tree> python3 tools/tests/rotation-dsl-tree.py`: `ok    dslcheck.py --check-engine`, `ok    compile_dsl.py --verify-migrations`.
- `docker exec -u 1000 wow-i1899a-builder bash /src/tests/run-offline-tests.sh /build/offline-tests`: `All tests passed (3517 assertions in 229 test cases)`.
- `rotation_manager` startup event: base `"dsl_rules":3709,"refused":0`; changed `"dsl_rules":3696,"refused":0`;
  `updates` row `2026_12_18_01_characters_bot_rotation_generated.sql` hash `1F4C0281...` (the committed file), reapplied
  by the updater (`Reapplying update ... '4765443' -> '1F4C028' (it changed)`).

## Rotation leg

The default strategy is `native` (`Bot.Rotation.Strategy = native`), so of the changed files only native Discipline
and Holy reach a bot; the voidspark files play only for a bot set to that strategy. Neither priest spec is in
`i1877a/den.stage`, so `den-priests-{base,after}.stage` (`make_stage.py`) stage that party with the Restoration druid
replaced by a Holy priest (10 parties, library `the-venomous-abyss/lfr/priest-holy.p50`) and by a Discipline priest
(10 parties, `priest-discipline.p50`): 20 concurrent Den of Nalorakk parties per arm (finder 3051), one slice, arms in
sequence because they need different rotation rows. Base arm = the base generated migration restored and the server
restarted (`./dev-loop.sh --stack i1899a --sql`), staged 15:01 PST; changed arm = the committed file, staged 15:29 PST
after the base bots were logged out (`bots logout`, 100 of 100).

`den-runs-{base,after}.tsv`: 20/20 runs finished per arm, 60/60 boss kills per arm, 0 deaths, 0 wipes; run seconds median
base 1340 (1244-1407), changed 1307 (1251-1386).

`rotation-welch.tsv` (per run the three kills pooled by duration; Frost, Guardian, Beast Mastery and Arcane pool both
healer variants):

| spec | n | base dps | changed dps | dps delta | cpm base / changed | cpm delta | Welch t |
|---|---|---|---|---|---|---|---|
| Priest-Discipline | 10/10 | 18 248 | 17 972 | -1.5 % | 51.2 / 50.0 | -2.3 % | -0.45 |
| Priest-Holy | 10/10 | 16 838 | 17 180 | +2.0 % | 43.4 / 43.7 | +0.6 % | +0.31 |
| DeathKnight-Frost | 20/20 | 52 003 | 55 702 | +7.1 % | 57.8 / 60.3 | +4.3 % | +2.14 |
| Druid-Guardian | 20/20 | 70 850 | 66 366 | -6.3 % | 79.2 / 79.6 | +0.4 % | -1.75 |
| Hunter-BeastMastery | 20/20 | 118 819 | 118 895 | +0.1 % | 48.7 / 48.4 | -0.7 % | +0.02 |
| Mage-Arcane | 20/20 | 95 481 | 94 740 | -0.8 % | 42.6 / 42.6 | -0.1 % | -0.12 |

Healing (`healing-runs.tsv`, healer role only): Discipline 12 048 -> 11 739 hps (-2.6 %, t -0.26), Holy 9 050 -> 9 816
(+8.5 %, t +1.03).

The two changed specs are inside the bounds (cpm within 5 %, |t| < 2 on damage and on healing). Frost Death Knight's
|t| 2.14 is on a spec no edit touches (no Death Knight file changed); its cpm moved +4.3 % with its damage, which reads
as the host rather than the rotation: the base arm ran while the host's load average was 29-45 (other slices), the
changed arm at 8-28. Priest Silence 15487 / Vampiric Embrace 15286 casts (`Combat.rotation.cast`, Lumeth*/Penitra*):
0 in the base arm and 0 in the changed one, the removed rules never fired.

## Scripts

`make_stage.py` (the arm stages), `diag.py` (DB2 owners of a spell), `healing_welch.py`; reused with the healer names
added: `i1881a/den_runs.py`, `i1870b/group_encounters.py`; as is: `i1881a/rotation_runs.py`, `i1881a/rotation_welch.py`.
`encounters/` = `telemetry i1899a encounter <id> --json` per kill (`base-*` encounters 1-60, `cfg-*` 61-120).
