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

## Run 2 (build 79feabe40bd2, `./stack.sh rev` = tree HEAD)
`paladin991.check` belongs to the run-1 boot (mod 1.0000) and no longer passes `--since-boot`; run 2 has `armA.check` and `armB.check`.
Banner: `TrinityCore rev. 79feabe40bd2 2026-11-13 00:38:17 -0800 (slice/slice-paladin991 branch)`.

### Arm A - counterfactual (Sacroret, trait rows for nodes 95179/95185 removed, localIdentifier 1)
Login 2026-11-13 ~08:47:40 UTC (`.bots login Sacroret`; an earlier 08:46:17 login attempt left it offline); no `.bots spec`. `armA.check --since-boot` -> 6 passed, 0 failed.

| observable | reading |
|---|---|
| knows | 431730 = 0, 461926 = 0, 427453 = 0 (Hammer of Light is a Wake of Ashes replacement, not a known spell), 255937 = 1 |
| trait rows after 50 s + saveall (and after the fight) | `SELECT COUNT(*) ... guid=47 AND traitNodeId IN (95179,95185)` = 0 |
| Wake of Ashes casts | 4 |
| Hammer of Light 427453 casts | 8 |
| Hammer of Light 429826 cleave result 0 | 7 (e.g. `primary Creature-0-1-1116-0-36-0000000476 hits 3 result 0`) |
| Sacrosanct Crusade barrier / heal / any | 0 / 0 / 0 |

### Arm B - versatility (Sacrovers, fresh, spec 70, level 90)
Login 08:52:57 UTC. `.bots knows Sacrovers 431730` = 1. `.bots cast Sacrovers 1126 self` -> result 0; 1126 in `.bots aura`. `armB.check` -> 1 passed.
`Sacrosanct Crusade barrier: caster Sacrovers spell 255937 maxhp 146540 pct 10 base 14654 mod 1.0300 add 15094 total 15094`
base = floor(146540 x 0.10) = 14654; add = round(14654 x 1.03) = round(15093.62) = 15094 > 14654.
Also `heal: caster Sacrovers extra 2 pct 7 base 10257 heal 10257 overheal 5570 barrier 17836`.
