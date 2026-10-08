# OUR framework vs stefalwow FollowshipBots — OUR side (Deadmines, map 36)

Slice `deadmines-baseline`, branch `slice/deadmines-baseline`, base rev `27b67ddceb`
(`bots`), worktree `stacks/active/deadmines-baseline/tree`. Everything below ran on
2026-10-04 (pacific) on that slice's own portless stack
(`wow-deadmines-baseline-{db,bnetserver,worldserver,client}`), never the live stack.

## Outcome

**BLOCKED before the first pull.** The framework's player-led dungeon path is intact and
ready, but this slice could not put the *owner* into the Dungeon Finder queue: the
queue is a client-side action, the client's pointer path was deleted on 2026-10-02
(roadmap item 326), and the client's remaining callable entry point (`JoinLFG`) is a
no-op without a *dungeon selection*, which only the (pointer-only) queue frame sets.
Nothing in the framework was changed; no core/config change was made.

## What WAS established (all verified on this slice)

### Stack and identity

Exact create line:

```
wow_stack op=new slice=deadmines-baseline bots=4 withClient=true
# -> Bot.AutoLogin.Min = 4, Bot.AutoLogin.Max = 4, WorldServerPort = 0
# -> containers wow-deadmines-baseline-{db,bnetserver,worldserver,client}; worktree on slice/deadmines-baseline
```

Binary base rev: `27b67ddceb` (`bots`); the worktree head at evidence time is the commit
carrying this file.

### The owner character — created with a console (not in-game GM) command

There is **no `.character create`** in this tree (`src/server/scripts/Commands/cs_character.cpp`
registers `delete|list|restore|old|customize|changefaction|changerace|changeaccount|erase|level|rename|reputation|titles`;
`cs_bot`-style creation exists only for *bots*: `.bots create`). The working path is
**`.pdump copy`** (console-capable, `cs_character.cpp` `HandlePDumpCopyCommand`):

```
.pdump copy Amelia 1 Ownerone       # console -> "Character loaded successfully!"
.character level Ownerone 20        # console -> "You changed level of Ownerone to 20."
```

* `Amelia` = the slice's cloned human paladin (guid 2, account 1) — copied, not renamed,
  so the owner is a fresh character `Ownerone` (guid 42) on game account `1#1`
  (`test@test`, the account the slice client logs into; `CLIENT_ACCOUNT_ID=1`).
* **GM on/off: no in-game GM was ever enabled.** Every setup line above ran on the
  *worldserver console*, which is `SEC_CONSOLE` and needs no `.gm on`. `.gm on|off` are
  `Console::No` in this tree (`cs_gm.cpp:53-54`) and cannot be driven from the console at
  all. So: **GM console commands = the `.pdump`/`.character` lines; the in-game
  character never had GM on** (rules out an "honesty" problem).
* After the level change: `Ownerone` guid 42, level 20, paladin, `map 34`
  (The Stockade — the pdump copies the source's position), `chromieTimeExpansionId = 5`
  (`cata`, the record whose mask `0x9` covers Classic — so the era gate for a Classic
  dungeon passes).

Verified row (slice `characters` DB, before entering the world):

```
guid  name      level  map  position_x  position_y  position_z  chromieTimeExpansionId  online
42    Ownerone  20     34   66.8395     0.820416    -23.0632    5                       0
2     Amelia    17     34   128.339     -23.1012    -30.3699    5                       0
```

### The bot pool (what the framework actually runs)

`Bot.AutoLogin.Min = Max = 4`, so the pool logged in the first four *enabled* roster
entries — **all four are warriors** (class 1, race 1 human), levels 30-42:

```
guid  name       level  class  enabled  online
6     Trailbot   30     1      1        1
7     Furybot    34     1      1        1
9     Levelbot   35     1      1        1
10    Everard    42     8→(1) 1        1     # Everard is class 8 (rogue) — see note
```

(`characters` join: guid 6/7/9 class 1 warrior; guid 10 Everard class 8 rogue.) The
remaining enabled roster entries (Hadrian paladin 34, Nolen warlock 21, Morlune priest 39,
Botwarrior warrior 35, Havoctest 60, …) stayed parked because `Max = 4`.

### Map id 36 / difficulty

Deadmines is **map 36** in the client data; the *normal* Deadmines LFG entry is
`LFGDungeons` id **6** (MapID 36, DifficultyID 1, RandomID 258, ContentTuningID 202);
the heroic entry is **326** (MapID 36, DifficultyID 2, RandomID 301); a third (2636,
DifficultyID 24) also exists. Read with `wow_db2 find LFGDungeons --where MapID=36`.

No difficulty was applied because the run never started — the framework sets the
instance difficulty as part of the LFG proposal/teleport (MapDb2Entries of the resolved
dungeon), not with a GM command; there is no `.difficulty` command in this tree
(`cs_misc.cpp` only *copies* a target's difficulty in the `.appear` path).

### The framework's player-led path, observed live

`.bots dungeon status` (console) on this slice, verbatim:

```
Bot dungeon queue: Bot.Dungeon.Enabled = 1, QueueWithoutPlayer = 0, DungeonId = 0 (0 = follow the waiting player's own queue), PartySize = 5.
Bots: 4 logged in, 0 queued by this manager (queued 0, role check 0, proposal 0, in dungeon 0).
| Trailbot       | Player-1-00000006        | none             | -                      | -       | -        | -       | - | 16 |
| Furybot        | Player-1-00000007        | none             | -                      | -       | -        | -       | - | 16 |
| Levelbot       | Player-1-00000009        | none             | -                      | -       | -        | -       | - | 16 |
| Everard        | Player-1-0000000A        | none             | -                      | -       | -        | -       | - | 16 |
No join proposal is waiting to be answered.
Instance runs driven by Bot.Dungeon.Goal.Enabled = 1: 0 (compiled dungeon guides keyed by instance map: 198).
Waiting real players: none (no non-bot session is in LFG_STATE_QUEUED).
```

This is the exact contract the framework ships (`configs/bots.d/bots.conf`, sections
`Bot.Dungeon.Enabled` / `.QueueWithoutPlayer` / `.DungeonId` / `.MaxLevelDelta` /
`.Goal.Enabled`):

* `Bot.Dungeon.Enabled = 1` + `QueueWithoutPlayer = 0` → the manager only **fills a real
  player already waiting in the finder** and never queues bots on its own;
* `DungeonId = 0` → it follows the waiting player's own resolved dungeon set;
* `Bot.Dungeon.Goal.Enabled = 1` → once the party is in `LFG_STATE_DUNGEON` on the
  dungeon's own map, `BotDungeonMgr` drives the run (pack pulls, party gather, role
  posture, loot, the human leash). 198 compiled dungeon guides are loaded, keyed by
  instance map — map 36's guide is among them.

So **`Waiting real players: none` is the single gate**: the framework is ready to fill
1 tank + 1 healer + 3 damage minus what the wait covers, generate/wake bots for short
roles (`BotLfgMgr` items 173/174/220), and drive the run — but a *non-bot* session must
first be in `LFG_STATE_QUEUED`.

## The blocker: the owner cannot be queued

The Dungeon Finder queue is a client action; a human queues by selecting a dungeon and
pressing "Find Group". The headless client has **no pointer** (the `click` op was
deleted on 2026-10-02, roadmap item 326 — `docs/history/xfree-click-delivery-2026-10-02.md`:
an off-rect press and a press reported *inside* the rect both sent **no** `CMSG_DF_JOIN`).
So the only remaining route is a **callable entry point driven over the keyboard**.

What was tried, in order (all typed into the client with `./client.sh deadmines-baseline type '<lua>'`,
screenshots committed beside this file under `stacks/active/deadmines-baseline/client-evidence/`):

| # | command (client, via `type`) | observed |
|---|---|---|
| 1 | `key i` | the Group Finder frame opens (`20261004-122737-df-open.png`) — Type shows the stale `Random Classic Dungeon`, the join button is greyed/disabled |
| 2 | `/wth queue` | the harness's own locator: `ScenarioQueueFrameFindGroupButton` exists, `OnClick-script=true`; it explicitly warns there is no pointer |
| 3 | `/run` listing every global whose name contains `LFG`/`Role` | `JoinLFG`, `SetLFGRoles`, `SetLFGDungeon`, `SetLFGDungeonEnabled`, `SetLFGComment`, `GetLFGRoles`, … all present |
| 4 | `/run print("TYPES", type(JoinLFG), type(SetLFGRoles), type(SetLFGDungeon), type(GetLFGRoles), type(GetLFGDungeonInfo), type(JoinSingleLFG), type(JoinLFG))` | `TYPES function function function function function function function` |
| 5 | `/run local ok,err=pcall(JoinLFG) print("JCALL",ok,err)` | `JCALL false Usage: JoinLFG(LE_LFG_CATEGORY)` — **callable, not blocked by taint** |
| 6 | `/run local a=pcall(SetLFGDungeon,6) local b=pcall(SetLFGDungeonEnabled,6,true) local c=pcall(SetLFGRoles,false,false,true) print("P",a,b,c,"CAT",LE_LFG_CATEGORY_LFD)` | `P true true true CAT 1` |
| 7 | `/run JoinLFG(1) print("SENT", GetLFGMode(1))` | `SENT` (no mode); **no `CMSG_DF_JOIN` ever appears in the worldserver log for Ownerone**, and `.bots dungeon status` stays `Waiting real players: none` |
| 8 | `/run print("INF", GetLFGInfoServer(1))` | all false/0/nil — the client holds **no dungeon selection**, so `JoinLFG` builds an empty set and sends nothing |
| 9 | `/run print("Q", pcall(LFGQueueFrame_JoinLFG))` | `Q false attempt to call a nil value` — that name does not exist on this client |
| 10 | `/run print("B1", pcall(ScenarioQueueFrameFindGroupButton_OnClick, ScenarioQueueFrameFindGroupButton))` | `B1 true` but the button is disabled, so no join |

Root cause, precisely: **`SetLFGDungeon(6)` returns success but does not populate the
selection `JoinLFG` reads** (`GetLFGInfoServer(1)` stays all-false), and the only thing
that *does* populate it is the queue frame's row-click handler — a pointer path that no
longer exists. The client-side join therefore never emits `CMSG_DF_JOIN`; the log for
Ownerone contains only `CMSG_DF_GET_JOIN_STATUS` / `CMSG_DF_GET_SYSTEM_INFO` /
`SMSG_LFG_PLAYER_INFO`, never `CMSG_DF_JOIN`.

Corroborating worldserver lines (verbatim, `stacks/active/deadmines-baseline/logs/worldserver/Server.log`):

```
CMSG_DF_GET_JOIN_STATUS [Player: Ownerone Player-1-0000002A, Account: 1]
CMSG_DF_GET_SYSTEM_INFO [Player: Ownerone Player-1-0000002A, Account: 1] for player
SMSG_LFG_PLAYER_INFO [Player: Ownerone Player-1-0000002A, Account: 1]
Ownerone: 1417 dungeon(s) locked by a Chromie Time timeline outside its era (era 'cata', record 5, mask 0x9), so the Dungeon Finder greys them out: Hellfire Ramparts (136), ...; select a timeline that covers the dungeon you want, then relog
```

The Chromie line is *benign here* (Classic is inside `cata`; 1417 non-Classic dungeons are
greyed), but it is worth noting because it is the same INFO line item 257 added.

## What would unblock (for whoever picks this up)

1. Restore a click path (the deleted `click` op), **or**
2. add a *client-side test-addon* entry point that both selects the dungeon and joins:
   the selection state `JoinLFG` reads is frame-local, so it is not settable from `/run`;
   an addon calling the frame's own row-select then `JoinLFG(LE_LFG_CATEGORY_LFD)` is the
   smallest hole. `JoinLFG` itself is **not** taint-blocked (step 5), which is why this
   is a small fix and not a dead end.
3. Alternatively, the all-bot path (`Bot.Dungeon.QueueWithoutPlayer = 1`,
   `Bot.Dungeon.DungeonId = 6`) needs no client at all and would exercise `BotDungeonMgr`
   in Deadmines — but that is a *config change* and a **bot-led** run, not the player-led
   shape this task asked to mirror, so it was deliberately not done.

## Evidence files

Screenshots (in `stacks/active/deadmines-baseline/client-evidence/`, not committed — the
reap deletes them; the probes are transcribed above):

```
20261004-122647-charlist.png      character list, Ownerone (L17 paladin) selected
20261004-122737-df-open.png       Dungeon Finder open, Type = stale "Random Classic Dungeon"
20261004-123128-after-b1.png      DF frame + harness overlay: GetLFGInfoServer all-false, Find Group greyed
20261004-123152-post.png / -123233-q.png   the /run probes' chat output
```

Reap note: the stack was reaped after this file was committed; the slice branch
`slice/deadmines-baseline` (carrying this evidence) is the surviving record.
