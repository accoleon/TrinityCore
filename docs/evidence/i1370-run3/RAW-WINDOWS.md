# i1370-run3 raw windows

Slice i1370c, binary built from 03add63df7 (worldserver.conf: MythicPlus.AffixLevels "4 7 10 12",
Logger.server.mythicplus=2), character Rayna (guid 8, level 90 by `character level`) alone in Kings' Rest. The raw output
is archived outside the tree under stacks/evidence-archive-2026-12-03/docs/evidence/i1370-run3/:

| file | md5 | what |
|---|---|---|
| addon-wip-MythicPlus.lua | 9139704cdd6ab4f46ab0879c584cae3c | the probe module (`/wth mplus`); inside a run the client marks target name, health and auras secret, so the aura reads are taken after the reset |
| keystone-affixes-20261203T234612Z.wth.log | fa0ec38d92d696bc05023979b33687f9 | keystone-affixes.test: client keystone links +2 none, +7 162:9, +12 9:10:147; weekly affixes 162,9,10,147 |
| run-plus2-20261203T234659Z.wth.log | 8fe3714d87a8da595ec114babbbeefac | run-plus2.test first pass (start of the +2 run; its assert named a creature Kings' Rest does not spawn) |
| after-plus2-20261203T235200Z.wth.log | e1f26ac4a5c0f2fa8d5c7e67e36fbdd4 | after-plus2.test: aura 206150 points [7,7] and tooltip "Health increased by 7%. Damage increased by 7%." on Mchimba, a Ghostly Brute and an Animated Guardian |
| run-plus12-20261203T235235Z.wth.log | 07c8dcb45518e44a3c0e0d8a6cbbd22e | run-plus12.test: fresh Mythic instance, +12 start, Challenger's Might asserts pass; its death step failed (see Blockers in the run report) |
| after-plus12-20261204T001226Z.wth.log | cbbe1df52ece29825e462fd63d07f395 | after-plus12.test: GetPowerLevelDamageHealthMod 2:7/7 7:50/50 10:84/84 11:102/102 12:122/122; points [167,189] Fortified trash, [189,156] Tyrannical boss, tooltips |
| check-output.log | cb32f41315444b0ba29eaefd8ef70740 | observe i1370c check scaling.check: 12 passed, 0 failed |
| server-mythicplus-lines.log | 0103f6da28e2f688130794e5bd2d80be | every Mythic+, CMSG_START/RESET_CHALLENGE_MODE and WTH reply line of the fix boot (first 5000) |
| plus12-keystone-frame-122pct.png | 7344b4023d3089c2b225481d32890048 | supporting: the client's keystone frame at +12 shows +122% health / +122% damage |
| plus12-die-no-death.png | d9d4e7d5dac7c0292bcd9f385c6854e7 | supporting: `.cheat status` Godmode OFF, `.die` on self, the character stays at full health |

run-plus12.test was trimmed after the archived pass: its death step moved to death-plus12.test, which did not pass.

Rerun on the binary built from d1ad731ce6 (Fortified and Tyrannical from the KeystoneAffix.db2 text; the DEBUG line names
boss and minion). scaling.check now reads this boot; the +167%/+189% and +189%/+156% lines above are from the earlier binary.

| file | md5 | what |
|---|---|---|
| run-plus12-20261204T005301Z.wth.log | 86fe6d60cf71837428d692a3a152bbf7 | run-plus12.test on d1ad731ce6: Animated Guardian and Ghostly Brute +167%/+167%, Mchimba +178%/+156% |
| check-output-db2-affixes.log | 0befa5b04547322956babdc4ed81c1e4 | observe i1370c check scaling.check: 10 passed, 0 failed |
| server-mythicplus-lines-db2-affixes.log | 1750809a81116059ed13163472aa43ff | every Mythic+ and CMSG_START/RESET_CHALLENGE_MODE line of that boot |
