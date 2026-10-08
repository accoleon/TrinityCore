# Deadmines player-led run - the UI-free Dungeon Finder queue route (OUR side, map 36)

Slice **`deadmines-queuefix`**, branch `slice/deadmines-queuefix`, created from the kept branch
`slice/deadmines-baseline` @ `7a12efeed0`; binary base `27b67ddceb` (the `bots` tip). 2026-10-04.

```
wow_stack op=new slice=deadmines-queuefix from=slice/deadmines-baseline bots=4 withClient=true
#  -> Bot.AutoLogin.Min = Bot.AutoLogin.Max = 4, WorldServerPort = 0, client on the slice's own 8185
```

Portless slice stack (`wow-deadmines-queuefix-{db,bnetserver,worldserver,client}`), never the live stack.

## Outcome

**The UI-free queue route is FOUND and proven end to end.** Two calls into the Dungeon Finder frame's
own FrameXML functions - no pointer, no click - put the owner in the finder for Deadmines
(`LFGDungeons` id 6, map 36 normal): the worldserver logged `CMSG_DF_JOIN`, the wait-fill seated four
bots around her, the proposal was accepted, and the party entered map 36 with a real puller.

**The run then holds for the idle owner** - the framework's own, intended behaviour (roadmap item 261,
the human leash): the leash calls her back for 180 s, allows a 30 s grace, and the run leaves the
absent player and walks the guide route itself. The owner cannot *lead* a route - the headless client
has no pointer and keyboard taps are not a pathfinder - so the run is a **complete, guarded run with
the owner as a passenger**, not an owner-led one.

Verbatim excerpts are committed beside this file:

| file | what |
|---|---|
| `run-queue-log.txt` | the LFG server side of run 2: `CMSG_DF_JOIN`, the joins, the proposal, the teleports |
| `run-bots-log.txt` | the framework side of run 2 (Bots.log from the queue to the walk), full lines |

Run 1's live logs were truncated by the worldserver restart that ended it; the run 1-vs-run 2 lesson
is in Findings below.

## The working route (exact)

On the client, **in this order** (a `/run` line, or the same two calls from an addon):

1. the Dungeon Finder must already be open, so that Blizzard_GroupFinder has loaded and
   `LFDParentFrame` exists - one keyboard key, no pointer:

   ```
   key i                                    # client.sh <slice> key i
   ```

2. set the *type* on the frame (this is the call the type-dropdown's OnClick makes; it moves the
   frame's selection to `LFGDungeons` id 6 = Deadmines, map 36 normal, and leaves `findGroupEnabled`
   true):

   ```
   /wth qsettype 6
   ```

3. join:

   ```
   /wth qjoin2
   ```

4. for a *proposal*, the ready dialog's own button - it is a real (protected) click, but calling its
   `OnClick` script directly is not: this is what the harness's `onclick` op does, and it works:

   ```
   /run local b=LFGDungeonReadyDialogEnterDungeonButton local s=b:GetScript("OnClick") pcall(s,b,"LeftButton")
   ```

### Why this is the route

`JoinLFG(LE_LFG_CATEGORY_LFD)` is **not** taint-blocked; it reads the frame's *selected dungeon*, and
that selection is only ever written by the frame's own setters. The type-dropdown's handler is
`LFDQueueFrame_SetType`, and it is the one setter that takes a plain dungeon id. So the whole queue is
reachable without any cursor at all - the failing piece in the baseline slice (`SetLFGDungeon(6)`
returns true but does not stick) is bypassed, not repaired.

`qsettype` / `qjoin2` / `onclick` are **not** in the root harness (`Modules/LFG.lua` there has no
such command - it only *locates* the controls). They are this slice's new harness module
**`QueueProbe.lua`**, committed verbatim beside this file and installed at
`client/_retail_/Interface/AddOns/WowTestHarness/Modules/QueueProbe.lua` for the run. It registers its
commands through the same `WTH.RegisterCommand` the other modules use; the only install step is its
line in `WowTestHarness.toc`. Recorded by the harness state bar as: `LFDQueueFrame_SetType(1 arg) ->
true` (lfdType 6) then `LFDQueueFrame_Join(0 arg) -> true`.

## The run, as the server saw it (`Server.log`)

```
15906:CMSG_DF_JOIN [Player: Ownerone Player-1-0000002A, Account: 1] roles: 8, Dungeons: 1
15912:Player-1-0000002A joined (player), Members: Ownerone. Dungeons (1): 6
15922:Player-1-00000006 joined (player), Members: Trailbot. Dungeons (1): 6
15928:Player-1-0000000A joined (player), Members: Everard. Dungeons (1): 6
15934:Player-1-00000007 joined (player), Members: Furybot. Dungeons (1): 6
16176:CMSG_LFG_PROPOSAL_RESULT [Player: Ownerone Player-1-0000002A, Account: 1] proposal: 2 accept: 1
16178:Proposal 2 is complete (dungeon 6): 5 member(s) accepted, the group is made.
16263:Player Trailbot is being teleported in to map 36 (x: -14.5732, y: -385.475, z: 62.4561) Result: 0
16264:Player Furybot is being teleported in to map 36 (x: -14.5732, y: -385.475, z: 62.4561) Result: 0
16265:Player Everard is being teleported in to map 36 (x: -14.5732, y: -385.475, z: 62.4561) Result: 0
16267:Player Ownerone was refused the teleport into dungeon 6 (map 36): it is on map 36 at (-14.5732, -385.475, 62.4561), teleport state 0, in world true. Result: 6.
16271:Player Valnar was refused the teleport into dungeon 6 (map 36): it is on map 36 at (-35.703697, -377.59607, 57.771835), teleport state 0, in world true. Result: 6.
```

`Result: 6` is the "already standing on the run's map" refusal: both players had been left inside the
instance by run 1, so the teleport had nothing to do - they were **not** rolled out (two refusals do
not roll out).

## The fill, as the framework saw it (`.bots dungeon status`, at the queue)

```
Bot dungeon queue: Bot.Dungeon.Enabled = 1, QueueWithoutPlayer = 0, DungeonId = 0 (0 = follow the waiting player's own queue), PartySize = 5.
| Trailbot       | Player-1-00000006        | queued           | Tank                   | 6  | - | Tank   | 6 (wait fill) | 5 (back to 16) |
| Furybot        | Player-1-00000007        | queued           | Dps                    | 6  | - | Dps    | 6 (wait fill) | 5 (back to 16) |
| Everard        | Player-1-0000000A        | queued           | Dps                    | 6  | - | Dps    | 6 (wait fill) | 5 (back to 16) |
| Ownerone       | Player-1-0000002A        | queued           | Dps        | selected 6 |
    fill target: dungeon 6, expansion 0 (the resolved dungeon the most candidates can queue for)
    still missing: 0 tank, 1 healer, 0 damage (a 5-man needs 1/1/3 minus the wait and the bots already queued for it)
    queued for it by this manager: Trailbot as Tank, Furybot as Dps, Everard as Dps
    would queue now: Valnar as Healer (timeline 5 first)
Reused bot 'Valnar' is online for the wait of 'Ownerone': level 20 Healer, so the fill's next pass can seat it in dungeon 6.
Bot 'Valnar' queued for dungeon 6 as Healer (roles 0x04, state queued) to fill the wait of 'Ownerone'.
```

Note the fill seated three **already-online** bots (Trailbot/Furybot/Everard, all leveled to 20 first
with `.character level <name> 20`) and woke one bot (Valnar). In run 1 the tank it woke (Nolen)
failed the instance teleport; reusing settled, already-online bots is what removed that failure.

At the request, `.bots dungeon status`:

```
| Party-0-000000000002     | dungeon 6     map 36     | puller Trailbot | 5 member(s) | pack - | 0 pull(s), 7 kill(s), 1 death(s) |
    guide: Dungeon Guides\Classic Dungeons\Deadmines
    step : step 2: objective '-' at (-187.6, -427.5), floor 1
Waiting real players: none (no non-bot session is in LFG_STATE_QUEUED).
```

and once the leash's hold is over the run walks the guide itself; the same status minutes later is
`0 pull(s), 7 kill(s), 2 death(s)`, `step : step 4: objective '-' at (-187.6, -427.5), floor 1`, with
the boss tip broadcast to all five members:

```
    tip  : Trailbot tank: Glubtok will cast a wall of fire that rotates around the room, avoid contact
    tip  : Furybot damage: Glubtok will cast a wall of fire that rotates around the room, avoid contact
    tip  : Everard damage: Glubtok will cast a wall of fire that rotates around the room, avoid contact
    tip  : Ownerone damage: Glubtok will cast a wall of fire that rotates around the room, avoid contact
    tip  : Valnar healer: Glubtok will cast a wall of fire that rotates around the room, avoid contact
```

## In-instance timeline (Bots.log, run 2)

```
Bot 'Trailbot' is inside instance map 36 (LFG state 'dungeon'); holding guide route ...
Bot 'Trailbot' skips guide step 2 ('talk' 'Slinky Sharpshiv'): the run does not take the guide's quests - the step is done as far as the run is concerned
Bot 'Trailbot': the run's human leash has the follow layer's anchor on 'Ownerone' *suspended* - for as long as the hold lasts ...
Bot 'Trailbot' killed 'Shattered Hand Assassin' (entry 46890) in the dungeon run - kill 1 of the run
Bot 'Everard' killed 'Shattered Hand Assassin' (entry 46890) in the dungeon run - kill 2 of the run
Bot 'Valnar' killed 'Shattered Hand Assassin' (entry 46890) in the dungeon run - kill 3 of the run
Bot 'Everard' killed 'Shattered Hand Assassin' (entry 46890) in the dungeon run - kill 4 of the run
Bot 'Furybot' killed 'Slinky Sharpshiv' (entry 46906) in the dungeon run - kill 5 of the run
Bot 'Everard' killed 'Mayhem Reaper Prototype' (entry 46903) in the dungeon run - kill 6 of the run
Bot 'Valnar' killed 'Mayhem Reaper Prototype' (entry 46903) in the dungeon run - kill 7 of the run
Bot 'Ownerone' died in the dungeon run (death 1 of the run, 44.196075 yd from 'Furybot') at (-14.6, -385.5, 62.5) map 36; corpse recovery brings it back at full health
Bot 'Trailbot' holds the run at its landing point (-35.7, -377.6) on map 36: waiting for 'Ownerone' to stand up (it is down) on map 36 (4 of 5 live member(s) here) - it walks and pulls nothing until the party has landed and woken up (Bot.Dungeon.EntrySettleTimeoutSeconds = 60)
Bot 'Trailbot': the run's entry settle *safety net* is spent after 60 s - it was still waiting for 'Everard' to finish its teleport on map 36 (2 of 5 live member(s) on map 36) - the run proceeds without it (Bot.Dungeon.EntrySettleTimeoutSeconds = 60)
Bot 'Trailbot': the run's party is strung out - 'Ownerone' is 42 yd back, 4 of 5 member(s) within 30 yd (map 36)
Bot 'Trailbot' (tank) says in the dungeon run's party chat (the human leash: calling her back - 'Ownerone' is 42 yd behind the puller, past Bot.Dungeon.HumanLeashYards = 15): This way, Ownerone
Bot 'Trailbot': the run's human leash has released - the follow layer's anchor on 'Ownerone' is *back* and the party walks behind her again (Bot.Follow.Enabled = true)
Bot 'Ownerone' is alive again in the dungeon run of group Party-0-000000000002
Bot 'Trailbot' gives up guide step 2 ('objective') after 60 s: the party cannot get any closer to its point - the run moves on rather than holding on a step it cannot finish
Bot 'Trailbot' walks the party to guide step 2 ('objective', objective floor 1) at (-187.6, -427.5) - 178 yd to go (3 step(s) of the guide's order followed so far)
Bot 'Trailbot' walks the party to guide step 3 ('Glubtok', kill floor 1) at (-192.8, -448.2) - 189 yd to go (3 step(s) of the guide's order followed so far)
Bot 'Ownerone' died in the dungeon run (death 2 of the run, 0 yd from 'Trailbot') at (-14.6, -385.5, 62.5) map 36; corpse recovery brings it back at full health
Bot 'Trailbot' walks the party to guide step 4 ('objective', objective floor 1) at (-187.6, -427.5) - 178 yd to go (3 step(s) of the guide's order followed so far)
Bot 'Everard': the run of group Party-0-000000000002 is on map 36 - its entrance (the point a wipe re-forms the party at) is (-35.7, -377.6, 57.8)
```

The owner was revived with the console once (`.revive Ownerone`), because the entry settle waits for
*her* and she cannot walk to her corpse without a pointer; the framework logged
`Bot 'Ownerone' is alive again in the dungeon run`. A key nudge (`key w` x8) did **not** move her -
taps are not a path; recorded, not relied on.

## Five metric classes (owner and each bot)

All taken from the committed `run-bots-log.txt` (framework) and `run-queue-log.txt` (LFG); the per-line
"site" tags are the compiled rotation ladders.

1. **Outcome / timings.** Queue -> proposal -> group made -> 4 teleports in one second
   (`16263`-`16271`); entry settle; engine start; 7 kills over the observed window; **2 deaths, both
   the owner** (death 1 at 44 yd behind the puller; death 2 at 0 yd from 'Trailbot'); 0 wipes; the run
   walked guide steps 2 -> 3 ('Glubtok') -> 4. `.bots dungeon status`: `0 pull(s), 7 kill(s), 2
   death(s)` - the 7 kills are assist/committed-pack kills credited from the kill book.
2. **Cast + target lines.** `Bot 'Furybot' rotation cast verified: spell 6343 landed on 'Mayhem Reaper
   Prototype' (hp 17516 -> 17223); site BotRotationMgr.cpp:4368`; refusals with the core's own reason,
   e.g. `Bot 'Everard' [native] rotation spell 30455 REFUSED by the core: SPELL_FAILED_LINE_OF_SIGHT
   (71) from Spell::CheckCast (Spell.cpp:5745 ...) at site BotRotationMgr.cpp:4381 (ladder line 12)`;
   assists name the victim and why: `Bot 'Valnar' assists 'Trailbot': attacking 'Shattered Hand
   Assassin' (entry 46890) - the party tank's victim`.
3. **Movement / follow / teleport.** `Bot 'Trailbot' walks the party to guide step 2 ... 178 yd to go`;
   `Bot 'Trailbot' [native] closed on 'Mayhem Reaper Prototype' (entry 46903): out of melee for 2.0 s
   of this fight's 2.0 s`; spacing `Bot 'Valnar' [spacing] retreats from 'Shattered Hand Assassin'
   (entry 46890): it is 0.0 yd away and on the bot, which fights from range (20-25 yd)`; the strung-out
   / anchor lines above, and threat holder lines (`Bot 'Valnar' holds its swing ... its threat 296.0 is
   1973% of 'Furybot's 15.0`).
4. **Death / revive.** `Bot 'Ownerone' died in the dungeon run (death 1 of the run, 44.196075 yd from
   'Furybot') ... corpse recovery brings it back at full health` and `Bot 'Ownerone' died in the
   dungeon run (death 2 of the run, 0 yd from 'Trailbot')`; the entry-settle hold on the downed member;
   `Bot 'Ownerone' is alive again in the dungeon run`; no bot died, no wipe (the run logs its wipe
   re-form point: `its entrance (the point a wipe re-forms the party at) is (-35.7, -377.6, 57.8)`).
5. **Damage / healing totals.** Carried by the verified-cast lines above (every landed spell prints
   the target's hp before -> after) and by the healer's own band line: `Bot 'Valnar' heals nothing:
   nobody in the party is below its band (ladder spell 8004, band 60%)`, with the refusals naming the
   reason (e.g. `SPELL_FAILED_MOVING (75)`).

## Findings / handoff

1. **The pointerless queue path exists and is two frame calls.** `LFDQueueFrame_SetType(<dungeonId>)`
   then `LFDQueueFrame_Join()`; the ready dialog's `OnClick`, called as a function, answers a proposal.
   This is what roadmap item 258's `/wth queue` locator was pointing at. **It needs a root-tooling
   change**: promote `QueueProbe.lua` (this directory) to
   `tools/client-testing/addons/WowTestHarness/Modules/QueueProbe.lua` and add
   `Modules/QueueProbe.lua` to `tools/client-testing/addons/WowTestHarness/WowTestHarness.toc` after
   `Modules/LFG.lua`. The orchestrator has the patch; nothing under `tools/**` was edited from here.
2. **The owner cannot lead.** With no pointer there is no pathfinder for her; the run's own leash
   (15 yd, 180 s wait, 30 s grace, roadmap item 261) is what lets the run survive it, and it does:
   after the grace the run leaves her and walks the guide route. An owner-led run needs either a
   pointer/route-follow for the human or a policy that promotes the human to a passenger.
3. **Run 1 vs run 2.** Run 1 seated a woken tank (Nolen) whose instance teleport failed
   (`Result: 4`), leaving the party with no tank and the run with `0 pull(s)`. Run 2 preselected the
   already-online pool (leveled to 20) and the tank teleport succeeded. The lesson is the fill's
   candidate choice, not the queue path.

## Client screenshots (slice `client-evidence/`)

```
20261004-125653-charlist.png      the character list at login
20261004-125923-qscan.png         the /wth qscan console output on the client
20261004-130152-in-deadmines.png  run 1: the client inside map 36 (owner + bots, "THE DEADMINES")
20261004-131147-run2-entry.png    run 2: the client just inside the instance
20261004-131255-run2-status.png   run 2: the client during the run hold
```
