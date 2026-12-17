# i1778h: dispels on staged raid finder Nek'zali (3470) against the reference kills

Stage `docs/reference/wcl/3470-raid-finder-nekzali.stage`, five concurrent 25-bot raids per wave (`--suffix`), finder
wing 3316 from the entrance. Each wave's bots were parked (`bots logout`) before the next wave was staged, so every wave
ran five raids on the stack.

- before = the bots tip 507aaad406 + fb96f23bef (the tip does not build: `-Wswitch` on `OrderKind::BattleRes` and
  `Defensive` in `BotInstanceControllerChat.cpp`; the two kinds get a label and a chat line).
- after, after2 = a90c3624e3: the rotation's own dispel walk skips a debuff type its row's dispel does not remove.

## Reference (8 stored raid finder kills, `scripts/ref_dispels.py`, `reference-dispels.txt`)
Essence Rend 1287434 (Magic, 15 s) is the only aura the reference raids dispelled (every `dispel` event pairs with a
Rend removal). 55 applications, dispelled 39 (0.709), expired 9, other early removal 3, doubled 0; landing to dispel
median 4.33 s, worst 14.31 s. Who: Restoration Shaman Purify Spirit 13, Restoration Druid Nature's Cure 8, Holy Paladin
Cleanse 7, Mistweaver Detox 5, Holy Priest Purify 3, Discipline Purify 2, Preservation Naturalize 1.

## Measure (`scripts/dispel_pulls.py`; `before/`, `after/`, `after2/pulls.txt`)

| side | pulls | Rend apps | dispelled | doubled | median / worst ms | casts per removed | tank low per pull | tank low median | deaths | kills, s |
|---|---|---|---|---|---|---|---|---|---|---|
| reference | 8 kills | 55 | 39 (0.709) | 0 | 4330 / 14310 | - | - | - | 0 | 137.0-204.9 |
| before | 5 | 19 | 19 (1.0) | 0 | 2874 / 12717 | 1.0 | 88.1 84.4 88.3 87.7 89.3 | 88.1 | 0 | 5/5, 140.9-149.8 |
| after | 5 | 18 | 18 (1.0) | 0 | 3588 / 9084 | 1.0 | 82.1 87.7 86.8 87.3 87.5 | 87.3 | 0 | 5/5, 138.5-144.1 |
| after2 | 5 | 18 | 18 (1.0) | 0 | 3622 / 11993 | 1.0 | 88.2 84.8 85.0 88.1 83.5 | 85.0 | 0 | 5/5, 136.4-145.3 |
| after pooled | 10 | 36 | 36 (1.0) | 0 | 3588 / 11993 | 1.0 | | 87.05 (min 82.1) | 0 | 10/10, median 140.9 |

Every dispel order reached an outcome (no_outcome 0 every side); no cast landed on a bearer another bot's open order held.
Essence Rend was the only dispellable debuff applied in the 15 boss pulls, so the after change (a type a row's dispel
cannot remove) is never reached in a boss pull: the boss sides run the same dispel path. The tank lows are boss
damage (pull 6 at 38.7 s: Possession Barrage 1292034, Latent Cultist 1288554, Soulcoil Rite 1288772 in the 3 s before);
no dispel cast or order is involved.

## Gap found and fixed: own dispels on a type the healer's dispel does not remove (`poison-bolt.txt`)
On the trash after Nek'zali, Venomfang Seer 261490's Poison Bolt 1290147 (Poison, 10 s) drew 4-8 Cleanse 4987 /
Nature's Cure 88423 casts per application within 0.5 s, from every Holy Paladin and Restoration Druid of the raid, and
each removed nothing (`result nothing`, aura 0); the aura expired. Before: 3 applications, 19 such casts, no dispel order
on the aura. Cause: Cleanse removes Poison and Disease, Nature's Cure Curse and Poison, only through Improved
Cleanse / Improved Nature's Cure (the effects' base points are 0, `Spell::EffectDispel` removes that many). The planner's
`TypeMaskOf` reads the effect value after spell mods and found no candidate, so the need was `NoCandidate`, which leaves
the bearer unclaimed, and the rotation's own walk (`FindDispelTarget`, `self_dispellable`) tested the gate's type list
only. Fix: `SpellRemovesType` checks the row's dispel (the rule's spell, now in `Context::StepSpell` while its target
gate resolves) against the type. After: Poison Bolt 0 (after) and 1 (after2, on Reglaeai) applications, 0 such casts.
Only one application landed after the fix: the after waves were parked sooner after their kill than the before raids.

Blessing of Sacrifice 6940 appears in `Combat.dispel.cast` with `nothing` (2-12 per window): it carries a dispel effect
and is cast as a cooldown, not a dispel row; it is not counted as a dispel.

Unit tests: `unit-tests.txt` (whole suite 3291 assertions / 208 cases, `[botdispel]` 136 / 11, pass). Raw: `RAW-WINDOWS.md`.
