# Item 1716 arcane2: Arcane Mage Clearcasting stacks

Slice i1716ar on bots fa344a48d4 + 2659b2025f (sql/updates/world/master/2026_12_13_13_world_clearcasting_stacks.sql).
Two concurrent raid finder Nek'zali raids from arcane2.stage (the c-x and d-p blocks of remeasure3.stage, unchanged),
with Bot.Stage.SkipFinderItemLevel = 1 in the slice's bots.conf.
- encounter 1 = c-x (Qd8PDF6ZC7MtLWXG#22 roster): kill 200.5 s, band 192.0-240.0 s
- encounter 2 = d-p (YrXcwT3CxzbGtPQg#1 roster): kill 188.7 s, band 156.1-195.2 s

Files: c-x/d-p-ref-players.{txt,json} = `telemetry i1716ar encounter N --ref CODE#FIGHT --players --stage <roster>.stage [--json]`;
summary.txt = `python3 summarize.py ...` (the remeasure3 JSONs at 460842fde2 for the before rows); arcane2.check(.out).

## remeasure2 -> remeasure3
No mage code changed between the two builds (`git diff --stat af16c36455 bad55cf5f9 -- src sql`: DK, DH, Shaman
scripts, the stage/finder code, the cast-row filter). The Arcane Missiles cast count did not move: 230 casts over the
8 bot-copies in remeasure2, 226 in remeasure3. Per-cast damage of every hit moved by about the same amount (Missiles mean
264 k -> 237 k, Prismatic Bolt 384 k -> 314 k, Arcane Orb 147 k -> 124 k), and the same bot swings as much between two
copies of one build: remeasure3 Thaenor 0.66 (p) / 0.91 (q), Batregler 0.68 / 0.95, Bogil 1.18 / 1.36. The drop is sample
variation in per-cast damage; the steady gap is the Missiles cast count (8.1-10.3 per minute against the reference's
12.3-14.6 in every remeasure3 copy).

## Cause
Clearcasting 263725 is CumulativeAura 1 with ProcCharges 1 (SpellAuraOptions); Improved Clearcasting 321420
(SPELL_AURA_ADD_FLAT_MODIFIER_BY_SPELL_LABEL, SpellModOp::MaxAuraStacks +2) lets it stack to 3. Its spell_proc row
(sql/updates/world/master/2026_11_20_03_world_mage_arcane_i1143.sql) had AttributesMask 8 (PROC_ATTR_REQ_SPELLMOD) only,
so the Arcane Missiles cast that used its spellmod dropped the aura's one charge (Aura::PrepareProcChargeDrop,
SpellAuras.cpp:1894) and Aura::ConsumeProcCharges (SpellAuras.cpp:1904) removed the aura with all its stacks. Every
Clearcasting gained while the buff was up was lost at the next Missiles. The rotation (contrib/bots/rotations/native/62_arcane.dsl)
pools Clearcasting to 2+ stacks while the Arcane Salvo is 18+, so most pooled stacks were thrown away.
Fix: AttributesMask 24 (PROC_ATTR_REQ_SPELLMOD | PROC_ATTR_USE_STACKS_FOR_CHARGES): a Missiles cast drops one stack.

## Arcane Surge damage row
The reference has the hit: `wcl-ref events 3470 --ref YrXcwT3CxzbGtPQg#1 --ability 365350` lists 6 casts, each with a
damage event of 61-71 k on Nek'zali or Echo of Jawae. The stored reference keeps only each player's top 5 damage
abilities, so it has no Arcane Surge row. The bots' hit is 29-136 k per cast (it scales with mana spent), below 0.5% of
their damage.
