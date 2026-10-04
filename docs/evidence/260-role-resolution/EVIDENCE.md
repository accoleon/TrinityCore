# role260 — roadmap item 260: an explicit finder/seat role beats the specialization

Slice `role260`, branch `slice/role260`, worktree `stacks/active/role260/tree`, based on `bots`
`2d9e146152`. Server-side only (no client). Two predicates changed, no other file:

- `BotLfgMgr::IsPartyTank(Player const*)` — `src/server/game/Bots/BotLfgMgr.cpp` (~line 3800)
- `BotRotationMgr::IsPartyHealer(Player const*)` — `src/server/game/Bots/BotRotationMgr.cpp` (~line 2864)

Both now compute `uint8 const role = uint8(<GetRole(guid)> & uint8(~lfg::PLAYER_ROLE_LEADER));` and,
when `role` is nonzero, return **its own bit** (`role & PLAYER_ROLE_TANK` / `PLAYER_ROLE_HEALER`);
the primary specialization's `ChrSpecialization` `Role` is the fallback **only when `role == 0`**.
`IsPartyHealer`'s `!bot || !_loaded` guard and its `ClassCanFillHealer(bot)` gate are unchanged and
still run before the role test. Both comment blocks now state that rule.

The observable is `BotDungeonMgr::GuideRoleIndex` → `GuideRoleName`, read by the guide-tip log line
(`BotDungeonMgr.cpp` ~2718), which reads `IsPartyTank` first, then `IsPartyHealer`, else damage.

## 1. Scenario (fixtures, declared)

Party of five from the pool, seated by the all-bot queue (`Bot.Dungeon.QueueWithoutPlayer = 1`,
fixed `Bot.Dungeon.DungeonId = 2356` = Neltharus, map 2519, df era — no Chromie Time fiddling):

| guid | bot | class | level | `primarySpecialization` | seated role |
|---|---|---|---|---|---|
| 6 | Trailbot | warrior | 30 | 73 (Protection) | Tank (`roles 0x03`) |
| 10 | Everard | druid | 42 | 64 → respecced to its seat's spec | Dps (`roles 0x09`) |
| 11 | Hadrian | paladin | 34 | 65 → respecced to its seat's spec | Healer (`roles 0x05`) |
| 12 | Nolen | monk | 21 | 270 | Dps (`roles 0x09`) |
| 13 | **Morlune** | priest | 39 | **256 (Discipline — a healer spec)** | **Dps (`roles 0x09`)** |

`Morlune` is the target: a healer-specced bot holding an explicit DAMAGE seat. Its
`characters.primarySpecialization` is 256 and is **left alone** because its rotation is pinned —
`character_bot_rotation (guid 13, spec_id 258 ('shadow'), strategy '')` — which is
`BotRotationMgr::TakeSpecialization`'s `GetStoredBotRotation(guid) != 0` → `BotSpecTake::Pinned`, so
`ApplyQueuedRoleSpec` for the Dps seat cannot respec it to Shadow. (It is the exact `.bots rotation
Morlune shadow` pin; `bot_rotation_spec` carries only `5 / 258 / "priest -> Shadow"` for the priest
class, so Shadow is the name the command takes.)

Slice-local config (`stacks/active/role260/configs/bots.d/bots.conf`, git-ignored, unchanged between
arms): `Bot.AutoLogin.Min = 5`, `Bot.AutoLogin.Max = 5`, `Bot.Dungeon.Enabled = 1`,
`Bot.Dungeon.QueueWithoutPlayer = 1`, `Bot.Dungeon.DungeonId = 2356`, `Bot.Dungeon.PartySize = 5`
(default), `Bot.ChromieTime.Expansion = "df"` (default; every bot's timeline covers Neltharus'
expansion 9). Roster: `enabled = 1` for guids 6, 10, 11, 12, 13 and 0 for every other
`character_bot_roster` row, so the online set is exactly those five and the seating is deterministic
(`sBotMgr->GetBotInfos()` iterates `std::map<ObjectGuid, …>` = ascending guid; `TakePartySlot` fills
tank → healer → damage). `Nolen` needed `.bots chromietime Nolen df` on the first boot (it carried a
timeline whose mask does not cover expansion 9, and the candidate filter said so); after that its era
persisted.

```
TD> .bots chromietime Nolen df
Bot 'Nolen' is now in Chromie Time 16 (df)
```

## 2. Arm A — shipped predicates (slice branch tip, `bots` `2d9e146152`, no source edit)

Banner (`./stack.sh status role260`, before any build):

```
  binary   : TrinityCore rev. 2d9e146152d3 2026-10-03 21:54:27 -0700 (bots branch) (Linux, x86_64, Release, Static)
```

Seat (the target is queued **Dps**, `0x09 = Dps | Leader`), and the run resolves the Neltharus guide:

```
Bot 'Morlune' queued for dungeon 2356 as Dps (roles 0x09, state queued).
Bot 'Morlune' is in a dungeon run driven by the compiled dungeon guide 'Dungeon Guides\Dragonflight Dungeons\Neltharus' on map 2519 (37 step(s)): the guide's boss order and coordinates take the party, the role-tagged tactics go to the members holding that role
```

The target's own guide-tip lines, at step 0 — **`(healer)`**, the wrong role:

```
Bot 'Morlune' (healer) guide tip (step 0, 'Dungeon Guides\Dragonflight Dungeons\Neltharus'): Players hit by "Dragon Strike" moderate damage followed by a DoT debuff for 14 seconds. [carried to the bot's own log only]
Bot 'Morlune' (healer) guide tip (step 0, 'Dungeon Guides\Dragonflight Dungeons\Neltharus'): When "Grounding Chains" are tripped, it will cause the player who did it to take moderate damage from "Slag Eruption." [the ground-hazard avoidance (Bot.Avoid.CombatHazards) is the mechanic for it]
```

And the step's DAMAGE tactic is addressed to the member resolved damage (`Everard`), never to
`Morlune` — the second, addressing half of the bug:

```
Bot 'Everard' (damage) says in the dungeon run's party chat (guide step 0, DAMAGE tactic): Melee should move away from Chargath during "Fiery Focus".
Bot 'Everard' (damage) guide tip (step 0, 'Dungeon Guides\Dragonflight Dungeons\Neltharus'): Melee should move away from Chargath during "Fiery Focus". [carried to the bot's own log only]
```

(`Morlune` still holds `primarySpecialization` 256 here: the run's own log says
`Bot 'Morlune' keeps its pinned rotation 'shadow' (spec stays 'discipline'); the LFG role 'shadow' does
not respec it.`)

## 3. Arm B — same slice rebuilt with the fix

`./stack.sh build role260` (one-TU incremental build; the deployed artifact is
`stacks/active/role260/deploy/worldserver`, the previous binary kept as `worldserver.prev`). Banner
(`Server.log:15860`):

```
TrinityCore rev. 2d9e146152d3+ 2026-10-03 21:54:27 -0700 (slice/role260 branch) (Linux, x86_64, Release, Static) (worldserver-daemon) ready...
```

Between arms the run state was reset deterministically so the *seats* are held by the fresh cycle
(a resurrected run holds no LFG role, so `GetRole` returns 0 and the spec fallback fires for a reason
that is not this bug): `.bots logout` on all five, then
`DELETE FROM group_member; DELETE FROM \`groups\`; DELETE FROM lfg_data;`, roster re-enabled, then
`op=down` + `op=up`.

The same queue lines, on the new binary:

```
Bot 'Trailbot' queued for dungeon 2356 as Tank (roles 0x03, state queued).
Bot 'Everard' queued for dungeon 2356 as Dps (roles 0x09, state queued).
Bot 'Hadrian' queued for dungeon 2356 as Healer (roles 0x05, state queued).
Bot 'Nolen' queued for dungeon 2356 as Dps (roles 0x09, state queued).
Bot 'Morlune' queued for dungeon 2356 as Dps (roles 0x09, state queued).
```

The pin still holds:

```
Bot 'Morlune' keeps its pinned rotation 'shadow' (spec stays 'discipline'); the LFG role 'shadow' does not respec it.
```

The target's guide-tip line now reads **`(damage)`**, and it is the step's DAMAGE tactic (which in arm
A went only to `Everard`); the HEALER tactics go to `Hadrian`, the member actually seated healer:

```
Bot 'Morlune' (damage) says in the dungeon run's party chat (guide step 0, DAMAGE tactic): Melee should move away from Chargath during "Fiery Focus".
Bot 'Morlune' (damage) guide tip (step 0, 'Dungeon Guides\Dragonflight Dungeons\Neltharus'): Melee should move away from Chargath during "Fiery Focus". [carried to the bot's own log only]
Bot 'Everard' (damage) guide tip (step 0, 'Dungeon Guides\Dragonflight Dungeons\Neltharus'): Melee should move away from Chargath during "Fiery Focus". [carried to the bot's own log only]
Bot 'Hadrian' (healer) says in the dungeon run's party chat (guide step 0, HEALER tactic): Players hit by "Dragon Strike" moderate damage followed by a DoT debuff for 14 seconds.
Bot 'Hadrian' (healer) guide tip (step 0, 'Dungeon Guides\Dragonflight Dungeons\Neltharus'): Players hit by "Dragon Strike" moderate damage followed by a DoT debuff for 14 seconds. [carried to the bot's own log only]
Bot 'Trailbot' (tank) guide tip (step 0, 'Dungeon Guides\Dragonflight Dungeons\Neltharus'): At 100 energy, "Fiery Focus" causes moderate damage every second until tripped with Ground Chains. [the ground-hazard avoidance (Bot.Avoid.CombatHazards) is the mechanic for it]
```

The run advanced normally on the new binary (`the run's entry settle is over - 4 of 4 live member(s)
are on map 2519 and awake; the party may advance now`). `RestartCount = 0` for both containers
(`docker inspect wow-role260-worldserver wow-role260-db`), no crash, no `Missing name` flood.

## 4. What changed, and what did not

* `BotLfgMgr::IsPartyTank` — role-first, bit-decisive; leader masked; spec fallback only for `role == 0`.
* `BotRotationMgr::IsPartyHealer` — same shape, guards unchanged.
* Nothing else: no new `Bot.*` key, no `.conf` change, no reformatting
  (`git diff --stat` = 2 files, +24/-7).

The guide's role-tagged addressing, `BotAI::ResolveThreatReference`'s "skip the healer",
`ResolvePuller`/`GetMarchAnchor` and heal targeting all read these two predicates, so the same seat
now decides for all of them; only the guide-tip line was measured here.

## 5. Not run / limits

* The log archive is not kept with the stack (reap discards it); these lines were read from
  `stacks/active/role260/logs/worldserver/{Server,Bots}.log` while the stack was live, and the `bots`
  logger's `Bots.log` is the file that carries the guide-tip line (not `Server.log`).
* Arm A's raw log file was overwritten by the arm-B boot; its lines above are the verbatim tool
  output captured before the rebuild.
* The `instance run: …` end-of-run summary line was not captured for either arm (the arms were read
  at the guide's first step, before any pull).
