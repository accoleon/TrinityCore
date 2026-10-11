# 207-healswap-openworld - the heal swap cannot fire in the open world: HELD 0 / TAKEN BACK 0 (0 swap events)

Slice `healswap207e` (measure only, no C++ edit). Verdict: **0 swap events in 6 driven attempts**, because
`BotRotationMgr::TryHealSwap` returns before it reads any health when the map is not instanceable
(`BotRotationMgr.cpp:4284`: `if (!bot->GetMap() || !bot->GetMap()->Instanceable() || !IsPartyHealer(bot)) return false;`).
`Bot.Heal.OpenWorld=1` only relaxes the *ladder's* `PartyMember` rung gate (`:5114`), not the swap's. The open-world
fixture therefore cannot test the re-aim at all; this is a gate, not a fixture failure. Because the return is silent,
there is no `heal swap: ... the cast is kept` debug line either (those are at `:4382`/`:4424`, after the gate).

## Binary
```
TrinityCore rev. cca53837bbca 2026-10-10 20:06:00 -0700 (bots branch) (Linux, x86_64, Release, Static)
```
(`./stack.sh exec healswap207e /usr/local/bin/worldserver --version`; the `bots` tip carrying the scored picker `:4035` and `TryHealSwap` `:4263`.)

## Fixture (open world, no instance)
Map 609 (Ebon Hold / Acherus, a non-instanceable map), all four within ~2 yd. The GM character (Chana, guid 1, account
1 sec 3; the client entered Chana, not Amelia, and `.tele`/`.go xyz` from Acherus did not move her, so the bots were
`.bots teleport`ed to her at `2415 -5621 376.8 609`). `.cheat god off` (the previous run's trap: god on made `.damage` a no-op).
`group_member` (one group, guid 1): members 1 Chana, 6 Trailbot (warrior 30 prot, tank), 10 Everard (mage 42, dps),
11 Hadrian (paladin 34, spec 65, healer). Seeding: `character_bot_rotation (11, 65, 'native')`, `character_spell`
633/19750/82326/20473/85673 for guid 11, `character_bot_roster.enabled = guid IN (6,10,11)`. `.damage` is authorised
already (rbac 192 -> 196 -> 498, no insert needed). Pools: `.modify hp 1000000` on tank and dps before each event.

Conf (slice `configs/bots.d/bots.conf`): `Bot.AutoLogin.Min/Max=3`, `Bot.Heal.Enabled=1`, `Bot.Heal.OpenWorld=1`,
`Bot.Heal.SwapEnabled=1`, `Bot.Heal.SwapDeltaPct=5`, `Bot.Heal.SwapFloorMs=700`, `Bot.Heal.SwapIntervalMs=1500`,
`Bot.Rotation.Enabled=1`, `Bot.Rotation.Debug=1`, `Bot.Rotation.LearnSpells=0`, `Bot.Questing.Enabled=0`,
`Bot.Dungeon.Enabled=0`, `Bot.Assist.Enabled=0`. `Logger.bots=2` (debug) so the swap's debug lines would print.

## Events (6 driven: tank hit, then dps hit while the healer casts on the tank)
Driver: `/target Trailbot`, `.damage T`, `/target Everard`, pause, `.damage D` (client `type`, ~1.4 s per command).
Event 1: T=300000, D=880000 (tank 70%, dps 12-14%). Events 2-6: T=400000, D=900000 (tank 60%, dps 10-12%).
A cast-time heal (19750) is in flight on the tank in events 2-6 (the `heals 'Trailbot' with ladder spell 19750` lines),
and the dps is >50 points below the tank, i.e. the swap's precondition other than the map gate is met. Counts over the
whole Bots.log (885 lines): `swaps its heal` = 0, `heal swap:` = 0.

Representative healer lines per event (the dps is picked directly on the next tick, as the scored picker predicts
for a >50 point gap: dps 50+88=138 beats tank 100+40=140? no - see below; no swap line sits between them):
```
Bot 'Hadrian' heals 'Trailbot' with ladder spell 20473 (band 85%; 'Trailbot' at 70%)
Bot 'Hadrian' heals nothing: nobody in the party is below its band (ladder spell 85673, band 60%)
Bot 'Hadrian' heals 'Everard' with ladder spell 20473 (band 85%; 'Everard' at 14%)
Bot 'Hadrian' heals 'Everard' with ladder spell 19750 (band 70%; 'Everard' at 15%)
Bot 'Hadrian' heals 'Everard' with ladder spell 20473 (band 85%; 'Everard' at 19%)
Bot 'Hadrian' heals 'Everard' with ladder spell 19750 (band 70%; 'Everard' at 20%)
Bot 'Hadrian' heals 'Everard' with ladder spell 20473 (band 85%; 'Everard' at 24%)
Bot 'Hadrian' heals 'Everard' with ladder spell 85673 (band 60%; 'Everard' at 26%)
Bot 'Hadrian' heals 'Everard' with ladder spell 19750 (band 70%; 'Everard' at 27%)
Bot 'Hadrian' heals 'Everard' with ladder spell 20473 (band 85%; 'Everard' at 29%)
Bot 'Hadrian' heals 'Everard' with ladder spell 19750 (band 70%; 'Everard' at 31%)
Bot 'Hadrian' heals nothing: nobody in the party is below its band (ladder spell 20473, band 85%)
```

Event 2, verbatim, from the run:
```
Bot 'Hadrian' heals 'Trailbot' with ladder spell 20473 (band 85%; 'Trailbot' at 60%)
Bot 'Hadrian' heals 'Trailbot' with ladder spell 19750 (band 70%; 'Trailbot' at 63%)
Bot 'Hadrian' heals 'Everard' with ladder spell 20473 (band 85%; 'Everard' at 12%)
```
Every event reads like this: the healer finishes (or re-picks after) the tank cast and then heals the dps; it never
prints `swaps its heal mid-cast`.

## Classification
HELD 0, TAKEN BACK 0, NO SWAP 6/6. The prediction (the swap re-aims at the dps but the same-tick re-pick hands the heal
back to the tank on role priority) is **neither confirmed nor refuted**: it is untested here, because nothing past
`Instanceable()` ran. Scoring note for whoever repeats it in an instance: with the tank at 60% and the dps at 12%, the
picker score is tank 100+40 = 140 vs dps 50+88 = 138, so the tank wins by 2; the dps wins the pick only when it is more
than 50 points below the tank (a tank at 70% and a dps at 12% gives 130 vs 138), so the hit sizes decide the outcome.

## What a next attempt owes
The swap is instance-only by construction (`:4284`), so the measurement needs a party inside an instance (the failed
previous attempt) or a separate decision to let the swap run open-world (a C++ gate change, out of scope: measure only).

## Raw
Archive: `stacks/evidence-archive-2026-10-11/docs/evidence/207-healswap-openworld/{Bots.log,GM.log}` with md5 in
`stacks/evidence-archive-2026-10-11/RAW-WINDOWS.md`.
