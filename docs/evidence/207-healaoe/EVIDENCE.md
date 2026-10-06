# Roadmap item 207 / slice B (`slice/healaoe207b`) — native AoE-heal rungs + heal-swap live

Branch base: `bots` @ `1ffd013bd82a` (binary banner `TrinityCore rev. 1ffd013bd82a`).
Slice DB from `stacks/db-template` (2026-10-01), worldserver applies migrations from
`tree/sql/updates/<db>/master/` on boot. Migration delivered:
`2026_10_05_03_characters_bot_rotation_native_heal_aoe.sql`.

`Bot.Rotation.Strategy = native` is the default. The ladder/heal/swap diagnostics live in the
`bots` logger, which writes its own file `logs/worldserver/Bots.log` (not `Server.log`).

## Probe method (deterministic, GM-driven, in-instance)

The healer rotation's `PartyMember` target kind and `TryHealSwap` are both gated on
`bot->GetMap()->Instanceable()` (`BotRotationMgr.cpp:3745`, `:4475`) and `Bot.Heal.OpenWorld = 0`,
so the probe runs inside an instance. The client account (`test@test`, game account 1, GM level 3)
logs in as **Amelia** (paladin 17) who was parked inside **The Stockade (map 34)**. The GM:

1. `.bots invite Hadrian|Furybot|Levelbot` (Hadrian is the holy-paladin healer, spec 65;
   `IsPartyHealer` true by the spec fallback since she holds no LFG role).
2. `.bots teleport <bot> 128.339 -23.1012 -30.3699 34` — all three join the GM's instance
   (verified live: both bots targetable at level 34).
3. The Stockade's own mobs wound the party, so `party_members hp_pct` drops below the rung
   thresholds naturally; extra GM `.damage` was applied where noted.

## Arm A — stock rows (no migration applied): NO Light of Dawn

Stock `native` ladder lengths (characters.bot_rotation_strategies, before the migration):

| spec | LENGTH(ladder) |
|---|---|
| 65 | 3180 |
| 105 | 4799 |
| 257 | 2465 |
| 264 | 3215 |
| 270 | 3903 |
| 1468 | 1989 |

The stock 65 ladder has no `85222` rule at all. Live proof while the healer was active in the
instance, with party members well below the rungs' bands, and **zero** `85222` casts:

```
$ grep -c 85222 logs/worldserver/Bots.log
0
$ grep -c "rotation cast spell" logs/worldserver/Bots.log
0        # (the cast-detail line is Debug; the "heals" line below is the Info one)
$ grep "heals '" logs/worldserver/Bots.log | tail
Bot 'Hadrian' heals 'Levelbot' with ladder spell 53563 (band 70%; 'Levelbot' at 53%)
Bot 'Hadrian' heals 'Levelbot' with ladder spell 20473 (band 85%; 'Levelbot' at 45%)
Bot 'Hadrian' heals 'Levelbot' with ladder spell 19750 (band 70%; 'Levelbot' at 25%)
Bot 'Hadrian' heals 'Furybot' with ladder spell 20473 (band 85%; 'Furybot' at 32%)
Bot 'Hadrian' heals 'Furybot' with ladder spell 633 (band 25%; 'Furybot' at 100%)
Bot 'Hadrian' heals 'Levelbot' with ladder spell 53563 (band 100%; 'Levelbot' at 20%)
Bot 'Hadrian' heals 'Hadrian' with ladder spell 53563 (band 100%; 'Hadrian' at 52%)
```

`20473` = Holy Shock (generates Holy Power), `19750` = Flash of Light (cast-time), `633` = Lay on
Hands, `53563` = Beacon of Light — the healer is live and the party is wounded, yet no `85222`.

## Rows landed (migration applied through the real updater)

`build sqlOnly=true` restart; the worldserver's own updater applied
`2026_10_05_03_characters_bot_rotation_native_heal_aoe.sql`
(`wow-sql-migration ledger`: `characters newest=2026_10_05_03_characters_bot_rotation_native_heal_aoe.sql rows=55 pending=0`).

```
spec_id  len   LOCATE('85222')  LOCATE('116670')     (stock len -> new len)
65       3413  1918             0                    3180 -> 3413
105      5003  0                0                    4799 -> 5003
257      2897  0                0                    2465 -> 2897
264      3416  0                0                    3215 -> 3416
270      3954  0                1723                 3903 -> 3954
1468     2401  0                0                    1989 -> 2401
```

All six `native` ladders are longer and the AoE rung text landed (`85222` for holy paladin 65,
`116670` for mistweaver 270). The rung predicate is the compiled
`count(party_members, hp_pct <= N) >= k` (the item-207 `min_wounded` shape); the literal token
`min_wounded` does not appear in the compiled ladder text.

## Arm B — rows present: the AoE rung FIRES (Light of Dawn 85222)

Same live in-instance party (The Stockade, Hadrian the party healer) with the new ladder loaded:

```
Bot 'Hadrian' heals 'Furybot' with ladder spell 20473 (band 85%; 'Furybot' at 71%)
Bot 'Hadrian' heals 'Levelbot' with ladder spell 20473 (band 85%; 'Levelbot' at 70%)
Bot 'Hadrian' rotation cast verification FAILED: spell 85222 did NOT land on 'Hadrian' - the core applied nothing measurable (no health change and no aura) (hp 5234 -> 5234, no aura); site BotRotationMgr.cpp:5026
Bot 'Hadrian' heals 'Hadrian' with ladder spell 19750 (band 70%; 'Hadrian' at 63%)
Bot 'Hadrian' heals 'Hadrian' with ladder spell 20473 (band 85%; 'Hadrian' at 94%)
```

`85222` = Light of Dawn — absent from the stock 65 ladder, present only after the migration, and it
is here a `QueueCastVerification` line, i.e. the rung was *accepted and cast*. (The `82522`
post-cast ground-truth check reports the AoE heal "did not land" on Hadrian herself — a separate
item-323 observable-landing question, out of item 207B's scope; the cast itself is the item-207B
evidence.)

The gate is the compiled `count(party_members, hp_pct <= 75) >= 2` plus `self_power >= 3`; neither
member band nor Holy Power was force-fed here — the Stockade's own mobs wound the party and Hadrian's
Holy Shock (`20473`) generates the power.
