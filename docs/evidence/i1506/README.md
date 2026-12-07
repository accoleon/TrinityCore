# Item 1506 - no solo questing in a heal spec (slice i1506)

Branch `slice/i1506` from bots 451b29ba9f. Binary `TrinityCore rev. 4a41f92d82b1` (runs 3-4 of the event log;
the first flips ran on 9eab57850d, the same spec code). Raw windows: `RAW-WINDOWS.md`.
Slice config: `Bot.AutoLogin.Min = 0`, `Max = 6` (party staging); `Bot.Dungeon.QueueWithoutPlayer = 1`,
`Bot.Dungeon.DungeonId = 12` for the finder check only, back to 0 afterwards.

## Solo flips (telemetry `Combat.spec.spec_set`, PST)
Bots picked by data: roster, level >= 10, no `character_bot_rotation` row. Jayson and Sarsam were already in a heal
spec in the template and flipped at their first spec check; the other four were put on a heal spec with `.bots spec`.
- Jayson L12 monk `09:34:38.551 {"from":270,"to":269,"from_name":"mistweaver","to_name":"windwalker","why":"solo_questing","same_main_stat":false}` then `Items.gear.role_set {"role":"own_spec","spec":269,"result":"provisioned","conjured":1,"equipped":1,"carried":12}`
- Sarsam L12 druid `09:34:08.571 {"from":105,"to":102,"to_name":"balance","why":"solo_questing","same_main_stat":true}` then `role_set {"spec":102,"result":"provisioned","conjured":10,"equipped":10}`
- Fanley L12 paladin `09:37:28.360 {"from":65,"to":70,"to_name":"retribution","why":"solo_questing","same_main_stat":false}` then `role_set {"spec":70,"result":"provisioned","conjured":7,"equipped":7}`
- Korban L12 priest `09:37:28.714 {"from":257,"to":258,"to_name":"shadow","why":"solo_questing","same_main_stat":true}` then `role_set {"spec":258,"result":"nothing","carried":18,"worn_better":3}`
- Argyll L90 shaman `09:37:28.737 {"from":264,"to":262,"to_name":"elemental","why":"solo_questing","same_main_stat":true}` then `role_set {"spec":262,"result":"nothing","carried":16}`
- Kozal L15 evoker `09:37:33.743 {"from":1468,"to":1467,"to_name":"devastation","why":"solo_questing","same_main_stat":true}` then `role_set {"spec":1467,"result":"provisioned","conjured":5,"equipped":5}`
Equipped main stats after `saveall` (`equipped-mainstat.txt`): Jayson AGI/INT leather + AGI weapon; Sarsam INT;
Kozal INT; Fanley STR weapon, STR/INT chest+belt, one INT cloth head (Silk Headband 7050, kept: the swap scores it
5.14 for Retribution against 0.03 for the conjured 44743).

## Finder seat (Stormwind Stockade, dungeon 12)
`./stack.sh party` seats: Korban healer, Sarsam tank, Fanley/Jayson/Kozal damage - no bot was in a heal spec, so the
healer seat went by class capability.
- `09:41:59.128 Korban {"from":258,"to":256,"to_name":"discipline","why":"lfg_role"}`; `09:41:59.129 Sarsam {"from":102,"to":104,"why":"lfg_role"}`
- Full clear, then `09:51:35.604 Korban {"from":256,"to":258,"to_name":"shadow","why":"lfg_restore"}`, `09:51:35.605 Sarsam {"from":104,"to":102,"why":"lfg_restore"}`
- No `solo_questing` row for Korban between 09:41:59 and 09:51:35.
- Re-queue: `09:51:39.361 Fanley {"from":70,"to":65,"to_name":"holy","why":"lfg_role"}` (queued, not grouped), no
  `solo_questing` until `09:56:38.412 Fanley {"from":65,"to":70,"why":"lfg_restore","detail":"it is logging out"}`.

## Roster mix
`.bots spec rebalance`: `Sarsam L12 Druid: balance -> guardian (tank)` / `online roles before: T 0/H 0/D 6 of 6 (initial 0); after: T 1/H 0/D 5`.
`.bots spec Agdem` (shaman on Initial, roster T 7 / H 4 / D 24): `auto pick damage 'enhancement'`.

Check: `observe i1506 check docs/evidence/i1506/i1506.check` -> 8 passed, 0 failed.
