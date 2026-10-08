# Deadmines (map 36) WITHOUT the Dungeon Finder — does the in-instance AI engage?

Slice `deadmines-probe`, branch `slice/deadmines-probe`, based on `slice/deadmines-baseline`
(which carries `docs/evidence/deadmines-baseline-ours.md`). Everything below ran on 2026-10-04
(pacific) on this slice's own portless stack (`wow-deadmines-probe-{db,bnetserver,worldserver,client}`),
never the live stack.

## Verdict

**owner-led in-instance run works without LFG: YES.**
With the owner and the four bots physically placed on map 36 (`LFG state 'none'`), the bots selected
targets, **assisted the owner's fight**, landed verified rotation casts and followed the owner — with
no `CMSG_DF_JOIN`, no LFG queue, no proposal and no group finder state anywhere. The part that stays
LFG-gated is only the *run driver* (`BotDungeonMgr` pack pulls / navigation): `.bots dungeon status`
reports `Instance runs driven by ...: 0`. The party combat/follow layer itself is gated on the
*instance map*, not on LFG.

## Setup (exact commands)

```
wow_stack op=new slice=deadmines-probe from=slice/deadmines-baseline bots=4 withClient=true
# -> Bot.AutoLogin.Min = 4, Bot.AutoLogin.Max = 4, WorldServerPort = 0
# -> worktree on branch slice/deadmines-probe; containers wow-deadmines-probe-{db,bnetserver,worldserver,client}
# (stack.sh warned the db-template predates slice/deadmines-baseline: the clone's roster/guides come
#  from the 2026-10-01 capture. The characters/roster used here are the template's, unchanged.)
```

Owner character, worldserver console (both are `Console::Yes`, no in-game GM ever enabled):

```
.pdump copy Amelia 1 Ownerone      # -> "Character loaded successfully!"
.character level Ownerone 20       # -> "You changed level of Ownerone to 20."
```

Verified row (`characters` DB): `guid 42, account 1, name Ownerone, level 20, class 2 (paladin),
race 1, map 34, chromieTimeExpansionId 5 (cata)`.

Bot pool (first four enabled roster entries, all `Bot.AutoLogin.Min=Max=4`):
`Trailbot` (guid 6, warrior 30), `Furybot` (guid 7, warrior 34), `Levelbot` (guid 9, warrior 35),
`Everard` (guid 10, rogue 42).

Client: `wow_client op=launch` then `op=enter-world` → `in world: Ownerone is online`.

## Party formation — the framework's own way

`.bots invite` is registered `Console::No` (`src/server/game/Bots/BotCommands.cpp:492`), i.e. in-game
only; there is no console verb that groups bots. The framework's documented path is a **real player's
`/invite`**, which the bots answer clientlessly (`Bot.AcceptInvites = 1`, patch 0004). Sent from the
headless client with `wow_client op=type` (which opens chat, types, and presses Enter):

```
./client.sh deadmines-probe type '/invite Trailbot'
./client.sh deadmines-probe type '/invite Furybot'
./client.sh deadmines-probe type '/invite Levelbot'
./client.sh deadmines-probe type '/invite Everard'
```

Result (`characters.group_member`, group 1 = `Party-0-000000000001`): Ownerone (leader) + Trailbot,
Furybot, Levelbot, Everard. Server log:
`LFGScripts::OnAddMember [Party-0-000000000001]: added [Player-1-00000006] leader [Player-1-0000002A] gstate: 0, state: 0` (and the same for 07/09/0A).

## Teleport into Deadmines (map 36)

Owner first (creates the instance for the group), then each bot (`game_tele` row `Deadmines`,
`map 36`, `(-16.4, -383.07, 61.78)`):

```
.tele name Ownerone Deadmines          # console, Console::Yes
.bots teleport Trailbot Deadmines      # console, Console::Yes (RBAC 1009)
.bots teleport Furybot  Deadmines
.bots teleport Levelbot Deadmines
.bots teleport Everard  Deadmines
```

Map/difficulty confirmation:

* `.bots position Trailbot` → `Bot 'Trailbot' is online at (-16.4, -383.1, 61.8) map 36` (and the same
  for the others); `wow_test` state bar `getLFGMode(1)` nil, and the addon's LFG state field reads
  `lfg_state: 3` (`3 = in an instance`).
* Client screenshot: objective tracker headed **The Deadmines** (`0/1 Glubtok defeated, 0/1 Helix
  Gearbreaker defeated, 0/1 Foe Reaper 5000 defeated, 0/1 Admiral Ripsnarl defeated, 0/1 'Captain'
  Cookie defeated`) and the chat line **`Dungeon Difficulty: set to Normal.`** The GM teleport lands
  the map at its default difficulty; no `.difficulty` command exists / was needed (MapID 36,
  DifficultyID 1 = the normal LFGDungeons entry 6).
* `Deadmines` (`game_tele`) is the *interior* map-36 point (the world entrance is the separate
  `TheDeadmines` row on map 0).

## Timeline — the bots engage (verbatim, `stacks/active/deadmines-probe/logs/worldserver/Bots.log`)

The bot logger writes to **`Bots.log`**, not `Server.log` (so `wow_stack op=logs`, which scans
`Server.log`, does not see these lines). Excerpts, with line numbers:

```
428  Bot 'Trailbot' is inside instance map 36 (LFG state 'none'); holding guide route 'Leveling Guides\Battle for Azeroth (10-70)\...' at step 21/21 - no step skips, no cursor write, no moves
429  Bot 'Trailbot' assists 'Ownerone': attacking 'Shattered Hand Assassin' (entry 46890) - it is attacking a party member and no tank holds it yet
430  Bot 'Trailbot' dismounted to assist 'Shattered Hand Assassin' (entry 46890)
431  Bot 'Trailbot' is in melee range of 'Shattered Hand Assassin' (entry 46890): 0.5 yd (its melee reach 5.0), threat 0.0
432  Bot 'Trailbot' is inside instance map 36; following 'Ownerone' (the group leader; guide route held)
433  Bot 'Trailbot' rotation cast verified: spell 6673 landed on 'Trailbot' (hp 11624 -> 11624, aura applied); site BotRotationMgr.cpp:4368
435  Bot 'Trailbot' rotation cast verified: spell 228920 landed on 'Shattered Hand Assassin' (hp 12819 -> 12698); site BotRotationMgr.cpp:4368
439  Bot 'Furybot' is inside instance map 36 (LFG state 'none'); holding guide route 'Leveling Guides\Legion (10-70)\Legion Intro' at step 159/159 ...
440  Bot 'Furybot' assists 'Trailbot': attacking 'Shattered Hand Assassin' (entry 46890) - the party tank's victim
442  Bot 'Furybot' is inside instance map 36; following 'Ownerone' (the group leader; guide route held)
443  Bot 'Trailbot' rotation cast verified: spell 435222 landed on 'Shattered Hand Assassin' (hp 11368 -> 11154) ...
446  Bot 'Trailbot' rotation cast verified: spell 23922 landed on 'Shattered Hand Assassin' (hp 10222 -> 9973) ...
464  Bot 'Levelbot' is inside instance map 36 (LFG state 'none'); holding guide route 'Leveling Guides\Legion (10-70)\Legion Intro' at step 159/159 ...
465  Bot 'Levelbot' assists 'Trailbot': attacking 'Shattered Hand Assassin' (entry 46890) - the party tank's victim
467  Bot 'Levelbot' is inside instance map 36; following 'Ownerone' (the group leader; guide route held)
469  Bot 'Levelbot' rotation cast verified: spell 23881 landed on 'Shattered Hand Assassin' (hp 4259 -> 3132) ...
506  Bot 'Everard' is inside instance map 36 (LFG state 'none'); holding guide route 'Leveling Guides\Classic (1-70)\...' at step 166/233 ...
509  Bot 'Everard' is inside instance map 36; following 'Ownerone' (the group leader; guide route held)
```

Later in the same session the bots re-picked fights as the mobs reset:

```
1139 Bot 'Levelbot' assists 'Trailbot': attacking 'Shattered Hand Assassin' (entry 46890) - it is attacking a party member
1143 Bot 'Trailbot' assists 'Trailbot': attacking 'Shattered Hand Assassin' (entry 46890) - it is attacking the tank itself
1146 Bot 'Everard' assists 'Trailbot': attacking 'Shattered Hand Assassin' (entry 46890) - the party tank's victim
1148 Bot 'Everard' rotation cast verified: spell 205021 landed on 'Shattered Hand Assassin' (hp 13137 -> 13137, aura applied) ...
1159 Bot 'Trailbot' rotation cast verified: spell 228920 landed on 'Shattered Hand Assassin' (hp 8922 -> 8022) ...
1160 Bot 'Levelbot' rotation cast verified: spell 23881 landed on 'Shattered Hand Assassin' (hp 4781 -> 3575) ...
1164 Bot 'Furybot' rotation cast verified: spell 23881 landed on 'Shattered Hand Assassin' (hp 3575 -> 2798) ...
```

Totals over the run: `rotation cast verified` = 24, `rotation cast verification FAILED` = 6,
`assists` = 7. (The FAILED lines are individual spell steps the core refused/absorbed — e.g.
`Furybot [native] rotation spell 184367 REFUSED by the core: unmapped result (34)` — not a missing
AI: other steps of the same ladder land.)

The owner was then walked deeper into the instance (`/run MoveForwardStart()` is **taint-blocked** on
this client; auto-run via NumLock, consumed by `wow_client op=key k:69`, works and the bots follow):
`BotAI: 'Everard' starts following 'Ownerone' (distance 2)` / `follows in slot 0/4` (and the same for
Levelbot 1/4, Furybot 2/4).

### The mobs engaged

The only hostiles on map 36 near the entrance are **four spawns of `creature_template` entry 46890,
`Shattered Hand Assassin`** (world DB `creature`: map 36 at `-68.9,-382.7`, `-15.4,-375.9`,
`-67.0,-374.0`, `-45.1,-384.5`). This is a foreign/repack spawn at the Deadmines entrance, not a
classic Defias; the framework engaged whatever hostile was actually there. No classic Deadmines pack
was reached (the owner's auto-run did not reach the deeper Defias packs before the probe ended), so
the *instance combat layer* is demonstrated on the entrance hostiles.

## The run driver is still LFG-gated (`.bots dungeon status`)

```
Bot dungeon queue: Bot.Dungeon.Enabled = 1, QueueWithoutPlayer = 0, DungeonId = 0 (0 = follow the waiting player's own queue), PartySize = 5.
Bots: 4 logged in, 0 queued by this manager (queued 0, role check 0, proposal 0, in dungeon 0).
...
Instance runs driven by Bot.Dungeon.Goal.Enabled = 1: 0 (compiled dungeon guides keyed by instance map: 198).
No join proposal is waiting to be answered.
Waiting real players: none (no non-bot session is in LFG_STATE_QUEUED).
```

So `BotDungeonMgr` (the pack-pulling run controller, the piece `Bot.Dungeon.Goal.Enabled` arms once a
party is in `LFG_STATE_DUNGEON`) does **not** run: no queue, no proposal, no `LFG_STATE_DUNGEON` →
`0` runs. That is the LFG-only half.

## Control — the same party in the open world

Teleporting the same party to an open-world `game_tele` (`TheDeadmines`, map 0; then `Goldshire`,
map 0) releases the hold:

```
Bot 'Everard' is back on world map 0; resuming guide route 'Leveling Guides\Classic (1-70)\...' at step 166/233 (the instance left the cursor untouched)
Bot 'Levelbot' is back on world map 0; resuming guide route 'Leveling Guides\Legion (10-70)\Legion Intro' at step 159/159 ...
Bot 'Furybot'  is back on world map 0; resuming guide route 'Leveling Guides\Legion (10-70)\Legion Intro' at step 159/159 ...
Bot 'Trailbot' is back on world map 0; resuming guide route 'Leveling Guides\Battle for Azeroth (10-70)\...' at step 21/21 ...
Bot 'Everard' step 166 travelled by taxi: 230 s vs walk 507 s ... boarded the taxi
```

In the open world the party layer is **inert**: over the observation window `assists` stayed at 7 and
`rotation cast verified` at 24 (no new entries), the bots did not follow the owner (they resumed
their own guide routes; Everard even took a flight path). So the in-instance engagement above is
*instance-gated*, not a generic open-world behaviour — and it is not "absent": it is the framework's
own in-instance party layer, and it works with LFG state `none`.

## Why it works without LFG (call site + config)

`BotAI::UpdateAI` (`src/server/game/Bots/BotAI.cpp`):

* `bool const inInstance = sBotQuestMgr->HoldsRouteInInstance(me);` (line 416).
  `BotQuestMgr::HoldsRouteInInstance` (line 3378) holds when `me->GetMap()->Instanceable()` and the
  bot's own guide route is not for that map — it never consults `LFGMgr` (it only *logs* the LFG state
  for readability: `LFG state 'none'`).
* Inside that branch `UpdateInstanceParty()` is called (line 448) — its only call site — and
  `UpdateInstanceParty` calls `UpdatePartyAssist(anchor)` (line 744) before `FollowPartyAnchor()`.
* `BotAI::UpdatePartyAssist` (line 1430) requires only: `Bot.Assist.Enabled`, a `Group*`, and
  `HasPartyMate()` (a group member that is not the bot, alive, on the same map). No LFG state.
* `UpdatePartyAssist` has **no other caller**, so outside an instance (`!inInstance`) a grouping bot
  falls to the goal path: `Questing` bots run their guide route, `Leveling` bots only follow the
  anchor — the party *assist* is instance-only by construction.

Config keys read (slice `configs/bots.d/bots.conf`, effective values):

```
Bot.Dungeon.Enabled         = 1
Bot.Dungeon.QueueWithoutPlayer = 0
Bot.Dungeon.DungeonId       = 0
Bot.Dungeon.Goal.Enabled    = 1
Bot.Assist.Enabled          = 1
Bot.Assist.Leash            = 40
Bot.Follow.Enabled          = 1
Bot.AcceptInvites           = 1
```

## Evidence files

Client screenshots (in `stacks/active/deadmines-probe/client-evidence/`, **not committed** — the reap
removes them; transcribed above):

```
20261004-125709-client.png       character list, Ownerone (L20 paladin) selected
20261004-125903-in-instance.png  inside The Deadmines, party of 5, "Dungeon Difficulty: set to Normal."
20261004-125954-after-walk.png   same, harness overlay + taint popup (MoveForwardStart blocked)
20261004-130150-deep.png         deeper in the instance, 4 bots around the owner
20261004-130331-world.png        open-world control (Westfall, "The Deadmines" entrance, map 0)
```

Reap note: the stack is reaped after this file is committed; the branch `slice/deadmines-probe`
(carrying this evidence) is the surviving record.

## What this does / does not settle

* **Settles**: the owner-led in-instance *party* behaviour (target selection, assist, rotation casts,
  follow) runs with no LFG at all — so the LFG queue is not a prerequisite for the in-instance AI.
* **Does not settle**: the LFG-only `BotDungeonMgr` run driver (pack pulls, party gather, route
  navigation) and the finder fill are still at `0` without a queued player/`LFG_STATE_DUNGEON`; and
  the instance combat was exercised on the entrance's foreign spawns (entry 46890), not on a classic
  Deadmines pack.
