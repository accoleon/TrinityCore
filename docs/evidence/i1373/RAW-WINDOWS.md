# Raw windows, item 1373

All under `stacks/evidence-archive-2026-12-04/docs/evidence/i1373/` unless named otherwise.

## Run 1

- `stacks/evidence-archive-2026-12-03/docs/evidence/i1373/venomous-abyss-encounters.log` (md5 230695df7cc1ee9e570553c4b2ba77df): the Server.log lines "The Venomous Abyss:" (encounter state changes and corpse loot) of the slice boot that ran encounters 1-7; encounter 0 (Nek'zali, DungeonEncounter 3470) went DONE in the previous boot of the same instance (lock completedEncountersMask 255 afterwards).

## Run 2 (scripted Nek'zali the Soulcoiler and Entombed Sentinels, Normal, difficulty 14)

- `venomous-abyss-abilities-boot1.log` (md5 250ec371bff45233538e1cfe6f7bc629): boot 1, instance 1. Full Nek'zali fight and full Entombed Sentinels fight through the 600 s Berserk; `venomous-abyss-abilities.check` 45 passed, 0 failed. Possession Barrage's fourth cast was 140.0 (3.5 s late, the event waited for the triggered Essence Rend channel), fixed before boot 2.
- `venomous-abyss-abilities-boot2.log` (md5 94a606205c35949ab40eb8dc08a01ddb): boot 2, instance 2 (fresh, after `unbind.test`). Nek'zali with the Barrage fix; in the Sentinels fight Blood of Ula'tek stopped its timeline at 269.7 s (the timeline returned when `UpdateVictim()` failed), fixed before boot 3. Check 38 passed, 7 failed (all Blood of Ula'tek counts).
- `venomous-abyss-abilities-boot3.log` (md5 ba4095e4587b4a8fe77a1ef5e10fd10e) and `venomous-abyss-abilities-boot3.check.out` (md5 77891fb0b64184efd7e703b2bf6ec702): boot 3, the final binary, fresh instance (`unbind-self.test`). Every Nek'zali line passes; the bots killed both Sentinels at about 392 s, before the fourth Stasis (406 s), the 600 s Berserk and stage 5, so those four lines fail in this boot (41 passed, 4 failed); boot 1 covers them.
- `nekzali-pull-20261204T094010Z.wth.log` (md5 84bc38c4e3e45af7f988c74c59f3eba9): the client's raid-difficulty answer for the boot 3 pull.
- `wcl-nekzali-normal.json` (md5 a3ac8d6fd1fbffa7db9f1b1c789d3879) and `wcl-sentinels-normal.json` (md5 edeb57eeef5fb9efeaadd134bd1bc2eb): Warcraft Logs v2 Normal (difficulty 3) kill fights, 6 reports each for DungeonEncounter 3470 and 3445: boss cast/begincast events relative to fight start, with target and caster health.
