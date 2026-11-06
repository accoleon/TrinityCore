# item 927 - Demon Hunter native ladders (baseline 100012, Havoc 577)

Slice `slice-i927`. Sources: `100012_demon_hunter_baseline.dsl`, `577_havoc.dsl` here are the copies of
`bot_rotations_dsl/native/` the migration `2026_11_05_06_characters_bot_rotation_demon_hunter_ladders.sql`
was compiled from (`compile_dsl.py --dir <copy of bot_rotations_dsl> --write`, header path rewritten to
`bot_rotations_dsl/`; the rest of the tree is byte-identical to the root tree, so a root recompile after
copying the two files gives the same SQL).

Spell ids the bots knew (`.bots knows`, HasSpell = 1, from the 21-id list in `knows.sh`):

| level | known (Havoc after 10) |
|---|---|
| 8 (no spec) | 344862 Chaos Strike, 344859 Demon's Bite, 1231411, 344865 |
| 10 | 344862, 162794, 232893 Felblade, 162243, 344859, 195072, 198793 |
| 11 | + 198013 Eye Beam, 258920 Immolation Aura; Felblade gone (talent build) |
| 12 | + 185123 Throw Glaive (Vashtwo also had 232893) |
| 14/15/16 | + 188499 Blade Dance |
| 19 | + 198589 Blur, 183752 Disrupt |
| 20/35 | + 191427 Metamorphosis, 232893 again; at 35 also 203555 Demon Blades |

Never known through 35: 370965/323639 The Hunt, 452487/452497, 201427/210152 (engine overrides, cast through
162794/188499 while Metamorphosis applies).

Fight windows (staged 1v1, `.character level` + `.bots teleport` next to spider spawn 312951 at (10858, 916);
times UTC; full table `bot_fight.tsv`, per-stage log counts `segments.out`):

| level | bot | fight start | duration | outcome | verified offensive casts on the spider (segments.out row) |
|---|---|---|---|---|---|
| 8 | Vashtar | 23:02:36 | 5.3 s | won, killed | 344859 x3, 344862 x1 (row 7) |
| 10 | Vashtar | 23:09:02 | 0.8 s | won, killed | 232893 x1 (row 9) |
| 12 | Vashtwo | 23:53:23, 23:55:33 | 2.7 s, 3.2 s | won, killed | 198013 x2 (row 17) |
| 15 | Vashtar | 23:19:56 | 6.7 s | won, killed | 198013, 188499 (row 12) |
| 20 | Vashtar | 23:22:11, 23:24:26 | 9.2 s, 11.4 s | won, killed | 198013 x2, 188499 x2, 344859 (row 13) |
| 35 | Vashtar | 23:26:49 (+9 more to 23:48) | 20.0 s (14-25 s) | all won, killed | 198013, 188499 x4, 162794 x2, 232893 (row 14) |

Before (item 914): level 8, 0 offensive casts in 22 engagements; level 34-35, time to kill 206 s vs time to
die 17 s, 25 NO_POWER + 4 BAD_TARGETS. After: 0 NO_POWER, 0 BAD_TARGETS, 0 DIED for both bots across every
archived Bots.log (`rg` over the archive), 0 retreats in any staged fight.

Quest run (fresh DH Vashtwo, level 8, goal questing, `.bots quest add 28726` + `.bots guide stage 12` of
Night Elf Starter, teleported into the cave): 12 spiders killed (28726 objective complete); the turn-in failed
3 times (the ender 49480 Tarindrella has no `world.creature` spawn), so 28726 was rewarded and 28727 added by
`.bots quest` and the guide staged at step 14; Githyiss (1994) killed at 23:45:51 (Chaos Strike/Demon's Bite
verified on it), objective 0 = 1, `character_queststatus` 28727 status 1 (complete). One retreat after it, at
step 34 (the 28727 turn-in walk) against 2 spiders.

`acceptance.check` / `acceptance.out`: 17 PASS. `vplan-step1.out` / `vplan-step2.out`: the live plan's two
reads on the slice.
