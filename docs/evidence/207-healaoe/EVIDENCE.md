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
