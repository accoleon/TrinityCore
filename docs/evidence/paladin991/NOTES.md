# Item 991 - Sacrosanct Crusade (431730), Retribution

Fix build 8c2adbc20b91 (banner matches slice commit). Bot Sacroret, spec 70, level 90, 6 Harvest Golems.
Check: `observe slice-paladin991 check --since-boot docs/evidence/paladin991/paladin991.check` -> 6 passed, 0 failed.

| observable | line |
|---|---|
| barrier | `Sacrosanct Crusade barrier: caster Sacroret spell 255937 maxhp 146540 pct 10 base 14654 mod 1.0000 add 14654 total 14654` (base == floor(146540 x 0.10); mod 1.0000: the bot has no versatility) |
| heal | `heal: caster Sacroret extra 2 pct 7 base 10257 heal 10257 overheal 0 barrier 9766` (7 == 5 + min(2,5); 10257 == floor(146540 x 0.07)) |
| cleave | `Hammer of Light 429826 cleave: caster Sacroret primary ... hits 2 result 0` |
| overheal into live barrier | barrier 14654 -> `heal ... overheal 10257 barrier 24813` (24813 = 14556 left + 10257) |
| nospell | 0 lines |

Not done: versatility case (`.bots aura` is read-only; `.bots give` of cloak 1270, versatility, is "not usable" by the bot's gear manager and was not equipped);
extra > 2 (only 2 other golems were in cleave range); counterfactual (the slice-guard refuses the characters-DB DELETE/UPDATE the task prescribes).
