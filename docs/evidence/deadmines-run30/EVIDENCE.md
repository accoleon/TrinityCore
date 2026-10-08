# Deadmines (map 36) - owner-led run with the restored pointer, real-click queue path

Slice **`deadmines-run30`**, branch `slice/deadmines-run30` (from `slice/deadmines-queuefix` @ `1b8b05dcec`);
binary `TrinityCore rev. 27b67ddceb31 2026-10-04 11:15:42 -0700 (bots branch)`; 4 bots, with client.

Portless slice stack `wow-deadmines-run30-{db,bnetserver,worldserver,client}` - never the live stack.
All times are host wall clock, `-07:00`; grim capture filenames in `client-evidence/` are the clock.

```
wow_stack op=new slice=deadmines-run30 from=slice/deadmines-queuefix bots=4 withClient=true launch=true
```

## 1. Setup (worldserver console, from the host - not in-game GM)

The owner is a fresh level-20 paladin copied from the slice's `Amelia` (guid 2, account 1, chromie
time 5 = cata, whose mask `0x9` covers Classic):

```
.pdump copy Amelia 1 Ownertirty          # "Character loaded successfully!"  (name "Owner30" is rejected: names are alphabetic only)
.character level Ownertirty 20           # "You changed level of Ownertirty to 20."
```

### Bot pool preselection (the FOUR already-online pool members are the four that get seated)

`Bot.AutoLogin.Min = Max = 4`; the pool's desired online set is the first `min(Max, enabled)` enabled
roster rows in **guid order**. At boot that set was `{6 Trailbot (protection warrior = tank),
7 Furybot (fury = dps), 9 Levelbot (fury), 10 Everard (frost mage = dps)}` - **three damage and no
healer**, which is what forced the prior run to wake a late fifth bot. I changed the online set so the
four held every seat:

```
.bots logout Levelbot                                  # park the surplus 3rd warrior (roster enabled=0)
#  -> the pool logged 'Hadrian' in (guid 11, paladin): "Bot login holder queued for Player-1-0000000B"
.bots rotation Hadrian holy                            # "Bot 'Hadrian' rotation set to 'holy'."
.character level Trailbot 20
.character level Furybot 20
.character level Everard 20
.character level Hadrian 20                            # all four: "You changed level of ... to 20."
.bots list
# Bot pool: active, 22 enabled of 35 rostered, 4 online
# | Trailbot | protection | | Furybot | fury | | Everard | frost | | Hadrian | holy |
```

Result at queue time: **1 tank + 1 healer + 3 damage from the four already-online bots**, owner = damage.

## 2. Queue - the REAL pointer click path (no QueueProbe)

`key i` (open the Finder) then pointer clicks; controls located from screenshots (`client-evidence/`):

| # | action | coordinate | capture | observed |
|---|---|---|---|---|
| 1 | open Finder | `key i` | `141206`/`140815-...` | Dungeon Finder panel |
| 2 | Type dropdown | `click 521 232` | `20261004-140831-type-dropdown.png` | dropdown opens (Follower/Specific/Random ...) |
| 3 | "Specific Dungeons" | `click 390 277` | `20261004-140840-specific-mode.png` | Type = Specific Dungeons |
| 4 | scroll to Classic | `/run LFDQueueFrame.Specific.ScrollBox:SetScrollPercentage(0.55)` | `20261004-141126-scroll-p55.png` | Classic Dungeons group + Deadmines (7-81) |
| 5 | tick Deadmines (left icon) | `click 259 319` | `20261004-141150-dm-tick2.png` | Deadmines row shows a tick |
| 6 | untick Gnomeregan (left icon) | `click 259 397` | (same) | only Deadmines ticked |
| 7 | **Find Group** | `click 388 499` | `20261004-141206-proposal.png` | `CMSG_DF_JOIN` below |
| 8 | ready dialog **Enter** | `click 575 306` | `20261004-141221-...` | proposal accepted, 5 teleports |

Steps 2-8 were delivered by `client.sh <slice> click X Y` (absolute seat-cursor warp +
`button left press/release`, the mechanism verified in `slice/mouse-verify`). Only step 4 (reaching the
Classic group in a new-style `ScrollBox` with **no wheel op**) used the scroll frame's own
`SetScrollPercentage`; every *selection* and the *join* are real clicks.

```
CMSG_DF_JOIN [Player: Ownertirty Player-1-0000002A, Account: 1] roles: 8, Dungeons: 1
Player-1-0000002A joined (player), Members: Ownertirty. Dungeons (1): 6
Player-1-00000006 joined (player), Members: Trailbot. Dungeons (1): 6
Player-1-0000000B joined (player), Members: Hadrian. Dungeons (1): 6
Player-1-0000000A joined (player), Members: Everard. Dungeons (1): 6
Player-1-00000007 joined (player), Members: Furybot. Dungeons (1): 6
CMSG_LFG_PROPOSAL_RESULT [Player: Ownertirty ...] proposal: 2 accept: 1
Proposal 2 is complete (dungeon 6): 5 member(s) accepted, the group is made.
```

`Dungeons (1): 6` = **Deadmines, map 36, normal** (LFGDungeons id 6). All five teleported in,
`Result: 0` - no refusal, no woken/created bot. The role map sent to the client was
Trailbot 0x02 Tank, Hadrian 0x04 Healer, Furybot/Everard/Ownertirty 0x08 Dps (1/1/3).

## 3. Timings (flagged)

| | time |
|---|---|
| queue accepted / party teleported | **~2026-10-04T14:12:30-07:00** (between shots `...141221` and the log read) |
| observation wrapped up | **~2026-10-04T14:19:20-07:00** |
| elapsed in map 36 | **~6.8 min** |
| 30-minute cap | **not reached** |

**FLAG: the observation window was cut short by the agent's request budget, not by the 30-minute cap
and not by a terminal state.** At wrap-up the run was live (guide step 2 of the Deadmines guide, 4
kills, 0 deaths) - it neither cleared nor wiped. This evidence reports what was observed up to that
point; it does not claim the run cleared or that the cap was exercised. `Server.log` carries no
timestamps, so entry/exit times are the grim capture clock, not a log line.

## 4. Five metric classes (owner + each bot)

### 4.1 Outcome / timings
Party `Party-0-000000000001`, map 36, puller **Trailbot**, 5 members. Entry-settle hold on the owner,
then the guide. At wrap-up: **0 pulls, 4 kills, 0 deaths** (`.bots dungeon status`), guide
`Dungeon Guides\Classic Dungeons\Deadmines`, step 2 (`objective` at -187.6,-427.5). Kills:

```
Bot 'Hadrian' killed 'Shattered Hand Assassin' (entry 46890) in the dungeon run - kill 1 of the run
Bot 'Hadrian' killed 'Slinky Sharpshiv' (entry 46906) in the dungeon run - kill 2 of the run
Bot 'Furybot' killed 'Shattered Hand Assassin' (entry 46890) in the dungeon run - kill 3 of the run
Bot 'Furybot' killed 'Shattered Hand Assassin' (entry 46890) in the dungeon run - kill 4 of the run
```

No boss was reached inside the observed window (guide still step 2); 0 wipes; 45 human-leash lines.

### 4.2 Cast + target lines
```
Bot 'Furybot' [native] peels with ladder spell 355: 'Shattered Hand Assassin' (entry 46890) at 100% hp, it is on 'Hadrian'
Bot 'Everard' [native] rotation spell 30455 REFUSED by the core: SPELL_FAILED_LINE_OF_SIGHT (71) from Spell::CheckCast (Spell.cpp:5745 via WorldObject::CastSpell, Object.cpp:2222) at site BotRotationMgr.cpp:4381 (ladder line 12)
```
29 `rotation cast verified` lines in the observed window (spell id, target, hp before -> after).

### 4.3 Movement / follow / teleport
```
Bot 'Trailbot' walks the party to guide step 2 ('objective', objective floor 1) at (-187.6, -427.5) - 179 yd to go (2 step(s) of the guide's order followed so far)
Bot 'Trailbot' [native] closed on 'Shattered Hand Assassin' (entry 46890): out of melee for 0.2 s of this fight's 0.2 s
Bot 'Everard' [spacing] steps aside from 'Furybot' (both parked 0.00 yd apart; bot 10-7)
Bot 'Everard' holds its swing on 'Shattered Hand Assassin' (entry 46890): its threat 7118.0 is 87% of 'Trailbot's 8210.5 (ceiling 80%, 1 enem(y/ies) in the party's fight); threat holder: 'Trailbot'
```
Plus the 5 teleport lines in §2 and the landing-hold line in §4.4.

### 4.4 Death / revive
**0 deaths in the dungeon run** inside the window (`died in the dungeon run` count = 0). The settle
hold held the party for the (alive) owner:
```
Bot 'Trailbot' holds the run at its landing point (-14.6, -385.5) on map 36: waiting for 'Ownertirty' to land on map 36 (4 of 5 live member(s) here) - it walks and pulls nothing until the party has landed and woken up (Bot.Dungeon.EntrySettleTimeoutSeconds = 60)
```
The 5 `is alive again in the dungeon run` lines are the post-teleport wake, not revives.

### 4.5 Damage / healing totals
```
Bot 'Hadrian' heals nothing: it is not in a party (ladder spell 20473, band 85%)
Bot 'Hadrian' heals nothing: nobody in the party is below its band (ladder spell 20473, band 85%)
```
Per-spell damage is carried by the verified-cast lines (hp before -> after, §4.2). The window was too
short (4 trash kills) for the heal band to trigger.

## 5. Could the owner lead? - verdict

**Partially, and not through this instance.** With the restored pointer the human character can be
driven, but there is no pathfinder available to her:

* **She moves** only with a *held* key. `client.sh key w` is a tap and does nothing; the hold is
  `client.sh <slice> exec "keyinject -d <ms> key k:17"`. Measured (DB after `saveall`):
  landed `(-14.6,-385.5)`, hold W 1.5 s -> `(-13.63,-376.22)`, hold A (turn) then W ->
  `(-21.29,-372.17)` (steering toward the tank at `(-39,-378)`), i.e. **~15 yd of real movement**.
* **She cannot pathfind.** Click-to-move is off (default; `Config.wtf` has no such CVar, `SetCVar` of
  the candidates had no effect, and clicking terrain at `260,420` / `700,380` moved her 0 yd). With
  only W/A/D she cannot round a corner: a 4 s W hold against geometry moved her **~1 yd**
  (`(-21.29,-372.17) -> (-22.32,-372.06)`), while the party walked on to `(-51,-376)`.
* I tried to enable click-to-move through the client's own Options UI (pointer path:
  `key Escape` x2 -> `click 620 212` on Game Menu "Options", `20261004-141748/141800/141822-options*.png`)
  but the request budget ended the attempt inside the search step; the option was not applied.
* The framework's own design carried the run without her: the **human leash** suspends the follow
  anchor, holds the party up to 180 s, then the tank walks the compiled guide itself and the run
  proceeds (this is exactly what happened; the leash logged 45 times and the tank advanced to -51).

So: the owner could be *moved* and *steered* by hand but **could not lead a route** - she has no
pathfinding and no world->screen aiming, so she cannot stay with the party past the first corner. The
run is therefore again a **guarded run with the owner as a marginal participant**, not an owner-led
one, and the missing capability is a `move-to <world x y z>` input (or click-to-move enabled) for the
human, not the queue path.

## 6. What this proves / does not

* **Proven:** the *real click path* queues Deadmines end to end - Finder -> Type dropdown ->
  Specific Dungeons -> Deadmines row tick -> Find Group -> ready-dialog Enter - with `CMSG_DF_JOIN`
  ... `Dungeons (1): 6`, a 1/1/3 proposal, and five clean teleports. The four **already-online**
  pool members were the four seated (no woken/created bot).
* **Not shown:** a full 30-minute run, any boss kill, any wipe, or owner-led navigation. The window
  closed at 4 trash kills / guide step 2 because the agent's budget ended, not the dungeon.

Assets: `run-metrics.txt` (verbatim excerpts + counters), `client-evidence/*.png` (setup, queue,
proposal). Note: the harness overlay was ON for these captures (`--no-harness` not used) because
`/wth` locators were in play; the overlay is a TOOLTIP-strata frame that ignores the mouse.
