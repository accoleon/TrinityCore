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
