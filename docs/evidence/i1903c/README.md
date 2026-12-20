# i1903c: idle stalls before The Hoardmonger in a +2 Den of Nalorakk (item 1903)

Scripts: `stalls.py <bots-events.sqlite> 8` (per party, seconds with no member damage, heal, steer or > 1 yd move;
windows >= 8 s; a party is (run_id, group)), `hoard.py <bots-events.sqlite>` (keystone timer start to the first
Group.pull.pull of The Hoardmonger 241812). Outputs: `*-before-i1902a.out` (the two i1902a +2 runs), `*-after.out`
(this slice; run_id 4 is the check run, run_id 2-3 earlier builds stopped mid-run), `run4-key-hold-gate.out`.

## Causes and fixes

1. Salmon Pool refused-click loop: slice/i1901a commit 28a6425ab43 cherry-picked (only its BotDungeonMgrMoveGate.cpp
   hunk; the BotAI.cpp walk-in hunk conflicts with the refactored bots tip and is not needed here).
2. Key-start healer hold (35-45 s): the healer carried no drink (`Items.consumable.none why=empty`) and
   `HealerReadyHolds` waited out BOT_DUNGEON_HEALER_HOLD_MS.
   - `BotConsumables::SupplyDrinks`: a healer or mana-power member, at its first out-of-combat tick in a run,
     carrying < 5 usable drinks is topped up to 20 of the strongest vendor-sold drink it can use (vendor lists, no
     extended cost or player condition; vendor price paid when affordable). Row `Items.consumable.supplied`.
   - `UpdateKeystone` gather phase: once gathered at the Font, the party waits (bounded 40 s) while a healer drinks to
     full or is under its ready line for mana with a drink. Rows `keystone result=drink|drunk|drink_gave_up`.
   - `HealerReadyHolds`: a healer short on mana that is not drinking and carries no drink is not held for
     (`healer_hold result=not_held why=no_drink`).
   Rules on plain values in `BotDungeonPrepRules.h`, Catch2 `tests/game/BotDungeonPrepRules.cpp`.
3. Fishing at the Salmon Pools (~20-28 s each): the pool's spellclick spell (Fishing 1239040 / 1239227) is a 22 s
   channel (SpellMisc Attributes[1] 0x21000004, IS_CHANNELLED), so `GateHeldClickSpell` makes it a held use. The
   nearest member is the puller, so the puller fished and its channel blocked its movement for 22 s; when another
   member fished, the walk regroup (`PartyGathered` walk) held on it as a 12 yd straggler (run_id 3 party d,
   420-441 s: `lead regroup holding ... 'Saedragliaxd' is 12 yd back`). Fix (generic, no map/npc/spell id): a held
   use goes to a non-puller member; the puller takes it only when no other member is eligible or walking to it; the
   walk regroup does not wait on a member channelling the held use it started (`GateHeldUsers`). Retail reference
   (docs/reference/den-of-nalorakk.md, The Foraging): "the tank in G fishes while the others click barrels" - the
   offerings are gathered in parallel. Our instance script credits the offering on the click (the pool loses its
   spellclick flag), so the bobber (gameobject 35591, type 17) is not clicked; the channel only roots its user.
   No guide data change was needed: the gate executor's change is generic.

## Result (check run, run_id 4, two parties at once from den-key2.stage, suffixes e and f)

| | before i1902a A | before i1902a B | after e | after f | retail 26582959 |
|---|---|---|---|---|---|
| timer start -> The Hoardmonger pull | 812.0 s | 850.8 s | 533.5 s | 531.2 s | 270 s |
| idle windows >= 8 s, whole run before | 3 (227 s) | 4 (199 s) | 0 to the kill | 1 (8 s, regroup) | |
| drink before the key | none (dry) | none (dry) | 13.9 s at the Font, before the timer | 13.0 s | |

Both parties killed The Hoardmonger (Group.pull.kill 241812). No idle window >= 15 s before the pull.
