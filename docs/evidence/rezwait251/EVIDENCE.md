# Roadmap item 251 — a corpse waits only while a resurrection is *actually possible*

Slice `rezwait251` — stack `stacks/rezwait251`, branch `slice/rezwait251`, worktree
`stacks/rezwait251/tree`. Server-side only: every decision below is a line of the slice's own
worldserver, and the client cannot influence it.

**Commits, in order** (`git log --oneline bots..HEAD`):

| sha | what |
|---|---|
| `33ea5c419f` | **the inherited work, unmodified** — item 251 as the killed agent left it in the worktree (5 files, +383/−92: `BotAI.cpp`, `BotAI.h`, `BotRotationMgr.cpp`, `BotRotationMgr.h`, `worldserver.conf.dist`) |
| `696f02f4de` | `ResolveRezWait`'s cross-instance identity fix (`GetMap()`, not the map id) + the dist line that names the instance |
| `4fec74ac17` | this evidence, started early so a kill could not lose the measured windows |
| `d8d6c64a55` | the finished evidence + `raw-window.txt` (all four arms) |

Raw lines: **`docs/evidence/rezwait251/raw-window.txt`** — every line quoted here, verbatim, in
order, with the docker log's UTC timestamps (Part 1) and the file-only DEBUG scan with its snapshot
line numbers (Part 2).

## 0. Build proof — the binary is this tree's

The inherited work had **never been compiled** (`git log bots..HEAD` was empty; the container was
running the stock `TrinityCore rev. 5cd95a7a6d43`, no `+`). It compiled on the first
`wow_stack op=build slice=rezwait251` (7 s incremental: `BotAI.cpp`, `BotRotationMgr.cpp`,
`BotDungeonMgr.cpp` … → `libgame.a` → `worldserver`) with **no errors to fix**, and the committed
fix compiled in 5 s.

```
$ docker exec wow-rezwait251-worldserver /usr/local/bin/worldserver --version
TrinityCore rev. 33ea5c419fb6+ 2026-09-30 00:14:50 -0700 (slice/rezwait251 branch) (Linux, x86_64, Release, Static)
```

* `+` = built from a **dirty** tree — the `696f02f4de` edit was in the worktree at build time, so the
  binary is not the stock `bots` revision the container ran before;
* `33ea5c419fb6` = the inherited-work commit, i.e. the binary is the inherited work **plus** the fix;

```
$ docker exec wow-rezwait251-worldserver grep -a -o -E "releases in|with no resurrection in sight|past Bot.CorpseRecovery.RezReachYards|carries resurrection|another instance of map|RezReachYards" /usr/local/bin/worldserver | sort | uniq -c
      3 RezReachYards
      1 another instance of map
      1 carries resurrection
      1 past Bot.CorpseRecovery.RezReachYards
      1 releases in
      3 with no resurrection in sight
```

Every sentence the arms below quote is a literal in that binary — including the fix commit's
`another instance of map`.

## 1. The fixture

One live **bot-only LFG run of dungeon 12 (The Stockade, instance map 34)** on Chromie Time record 5
(`cata`) — the run shape items 247/265 used. The measured window is **07:21:23–07:30:01 UTC**
(the container's clock; the docker log timestamps in `raw-window.txt`), nine minutes of live run
inside which the party killed `Lord Overheat` and was fighting `Hogger` (kill 55 of the run).

### 1.1 The party, and **who carries a resurrection** — the measurement the design turns on

The pool was pinned to five bots with `.bots chromietime <bot> cata`; the sixth online bot (a monk,
which *would* carry one) was kept out of the queue with `.bots chromietime Nolen off`, so the
party's carrier set is exactly this:

| bot | class | level | LFG role | carries a resurrection? |
|---|---|---|---|---|
| `Hadrian` | paladin | 28 | **Healer** | **yes** — out of combat `7328`, battle res `391054` |
| `Trailbot` | warrior | 30 | Tank | **no** |
| `Furybot` | warrior | 33 | Dps | **no** |
| `Levelbot` | warrior | 35 | Dps | **no** |
| `Everard` | mage | 40 | Dps | **no** |
| `Nolen` | monk | 20 | *not in the party* | (would carry `115178`) — kept out on purpose |

The carrier columns are **measured, not assumed**: `ResolveRezWait` asks item 247's
spellbook-by-effect cache for every alive member at the first death, and `Logger.bots = 2` prints it:

```
'Everard' resurrects with, out of its 163 known spell(s): out of combat 0 (0 = none), battle res 0 (0 = none)
'Levelbot' resurrects with, out of its 185 known spell(s): out of combat 0 (0 = none), battle res 0 (0 = none)
'Furybot' resurrects with, out of its 185 known spell(s): out of combat 0 (0 = none), battle res 0 (0 = none)
'Hadrian' resurrects with, out of its 174 known spell(s): out of combat 7328 (0 = none), battle res 391054 (0 = none)
```

So the party is exactly the case the row was written about: **one carrier** (a paladin healer, and
note the decision names its *out-of-combat* `7328`, the slot `ResurrectSpellOf` prefers), the other
four carrying nothing — a **capability** reading, not a class list (a healer-class bot that had
learned nothing would read `0` here exactly as the warriors do).

### 1.2 The run is real, and so are the deaths

All five enter through the finder's own teleport, into **one** instance (item 265's split is not in
play), and the deaths below are the instance's mobs killing the bots — e.g.

```
Player Trailbot is being teleported in to map 34 (x: 66.8395, y: 0.820416, z: -22.9799) Result: 0   … ×5
Bot 'Trailbot': the run's party is gathered - 5 of 5 member(s) within 30 yd (map 34, pack none)
Bot 'Hadrian' DIED: killer 'Riverpaw Looter' (entry 46251, level 30), map 34 at (141.4, 85.0, -33.3) (instance)
Bot 'Hadrian' died in the dungeon run (death 11 of the run, 92.3402 yd from 'Everard') at (141.4, 85.0, -33.3) map 34; corpse recovery brings it back
```

No GM kill and no forced death: every hold line below is a death a Stockade mob caused.

### 1.3 Fixture tuning, declared

| key | from → to | why |
|---|---|---|
| `Bot.Dungeon.PackRadius`, `MaxPackSize`, `PullMaxEngaged`, `PullMaxNearby`, `PullMinHealthPct` | 12/5/3/12/35 → **20/10/10/24/0** | with the shipped values the party killed **36 mobs without one death** (the arms need deaths); this opens the pull so it over-pulls |
| `Bot.Heal.Enabled` | 1 → **0** | the five-bot party out-heals Stockade; with the healer strategy off the chain of deaths arm B needs actually happens. Restored afterwards; it is not a term in any decision |
| `Bot.CorpseRecovery.RezReachYards` | 150.0 → **20.0** | arm C's own knob: lowering the bound puts a death 20–100 yd away on the "carrier cannot reach" side inside a Stockade-shaped instance without a 150+ yd walk. `.reload config` applies it live (the key is read per decision — `raw-window.txt` shows the same corpse class waiting at bound 150 and releasing at bound 20) |
| `Bot.Dungeon.WipeDeaths` | 3 → **5** → **3** | 5 keeps the wipe off arms A/B/C's own holds; back to 3 (the shipped default) to produce arm D deliberately |
| `.bots teleport Hadrian 147.4 102.7 -35.2 34` | once | arm B needs the *only carrier* at risk; the teleport (one line in the log) put the paladin into the room the party was about to fight in. The deaths that followed are the room's mobs', not a GM kill |

Every one of these was put back to the slice's previous value once the window was harvested (the
pull knobs, `Bot.Heal.Enabled`, `RezReachYards` and `WipeDeaths`), so the slice conf is not left in a
fixture state.

`Bot.Resurrect.Enabled = 0` throughout: item 247's assistant is off, so the arms measure the
**release decision** rather than a raise that would end a hold early. The live stack, the branch
tree's other files and the `bots` branch were never touched.

## 2. Arm A — Carrier → the corpse **waits**

**Fixture.** A non-carrier dies while `Hadrian` (the only carrier, `7328`) is **alive** in the same
instance and within the bound. The killing blow is the run's own fight.

| # | corpse (class) | carrier | line's distance | bound in force | line's hold | released after | wall clock (death → release) |
|---|---|---|---|---|---|---|---|
| A1 | `Trailbot` (warrior) | `Hadrian` `7328` | 61.0 yd | 150 | 94.9 s | **94.9 s** | 07:21:23 → 07:22:58 |
| A2 | `Levelbot` (warrior) | `Hadrian` `7328` | 56.6 yd | 150 | 95.9 s | **95.9 s** | 07:22:09 → 07:23:45 |
| A3 | `Furybot` (warrior) | `Hadrian` `7328` | 18.7 yd | 20 | 95.2 s | **95.2 s** | 07:25:11 → 07:26:46 |
| A4 | `Trailbot` (warrior) | `Hadrian` `7328` | 4.5 yd | 20 | 94.9 s | **94.9 s** | 07:27:00 → 07:28:35 |
| A5 | `Levelbot` (warrior) | `Hadrian` `7328` | 5.7 yd | 20 | 95.9 s | **95.9 s** | 07:27:02 → 07:28:38 |
| A6 | `Trailbot` (warrior) | `Hadrian` `7328` | 6.8 yd | 20 | 94.9 s | (cut by arm D) | 07:29:18 |
| A7 | `Levelbot` (warrior) | `Hadrian` `7328` | 11.9 yd | 20 | 95.9 s | (cut by arm D) | 07:29:25 |

**A1, verbatim — the whole of the requirement: the carrier, the spell, the distance, and the
`GroupRezWaitMs` hold, not the `ReleaseStallMs` stall:**

```
Bot 'Trailbot' died on dungeon map 34: the dungeon death rule holds its corpse for 94.9 s because 'Hadrian' carries resurrection 7328 and stands 61.0 yd away (Bot.CorpseRecovery.RezReachYards = 150) before it revives at the dungeon entrance (Death.DungeonReviveAtEntrance = 1, group_can_rez = 1)
Bot 'Trailbot' came back by the dungeon death rule: it was dead for 94.9 s on map 34 and stands at the dungeon entrance (66.8, 0.8, -23.0) world_safe_loc 3599 (Death.DungeonReviveAtEntrance)
```

* `because 'Hadrian' carries resurrection 7328` — **the carrier and the spell** the wait is for;
* `stands 61.0 yd away (… RezReachYards = 150)` — **the distance and the bound** it was accepted
  against;
* `94.9 s` = `GroupRezWaitMs` 90 000 ms + this corpse's deterministic jitter (4.9 s) — the **wait**
  side, and `group_can_rez = 1`;
* the release is the dungeon entrance path (`world_safe_loc 3599` = `(66.8, 0.8, -23.0)`, the
  Stockade entrance items 241/247 measured), **not** the map's graveyard.

**A3, verbatim — the same wait at a 20 yd bound**, so the wait is not a function of the number:

```
Bot 'Furybot' died on dungeon map 34: the dungeon death rule holds its corpse for 95.2 s because 'Hadrian' carries resurrection 7328 and stands 18.7 yd away (Bot.CorpseRecovery.RezReachYards = 20) before it revives at the dungeon entrance (Death.DungeonReviveAtEntrance = 1, group_can_rez = 1)
Bot 'Furybot' came back by the dungeon death rule: it was dead for 95.2 s on map 34 and stands at the dungeon entrance (66.8, 0.8, -23.0) world_safe_loc 3599 (Death.DungeonReviveAtEntrance)
```

Every arm-A hold whose release ran to its end (A1–A5) was *measured* by that release, and the
announced hold and the measured hold agree to the tenth of a second in all five (the last two,
A6/A7, are the corpses arm D's wipe cut short — §5). The design's point holds against the dead
class-list rule: the carrier here is the **paladin's** resurrection, and the wait follows the
*spellbook*, not the class.

## 3. Arm B — NoCarrier → the corpse **releases**

**Fixture.** The only carrier is the corpse (or is already dead), so **no alive party member carries
a resurrection at all** — the case the old `group_can_rez` healer-class list could not see (it did
not ask *whether the healer ever learned its resurrection*, and it could not see the death knight's
single one either).

| # | corpse (class) | why no carrier | line's hold | released after | wall clock |
|---|---|---|---|---|---|
| B1 | `Hadrian` (paladin — *the* carrier, killed by `Lord Overheat`) | the only carrier is the corpse | 26.5 s | **26.5 s** | 07:25:39 → 07:26:05 |
| B2 | `Hadrian` again (death 11 of the run, killed by `Riverpaw Looter`) | the only carrier is the corpse | 26.5 s | **26.5 s** | 07:27:05 → 07:27:31 |
| B3 | `Furybot` (warrior) | `Hadrian` is still dead at that tick | 25.2 s | **25.2 s** | 07:27:10 → 07:27:36 |
| B4 | `Hadrian` again (killed by `Riverpaw Slayer`) | the only carrier is the corpse | 26.5 s | **26.5 s** | 07:29:35 → 07:30:01 |

All four deaths are the instance's mobs' (`Bot 'Hadrian' DIED: killer 'Lord Overheat' (entry 46264,
level 32), map 34 at (131.5, 53.1, -33.4) (instance)` for B1) — the run killed the party's healer
inside its own fight, and the corpse was the only member that carried anything.

**B2, verbatim — the log names NoCarrier as the reason, and the hold is the *stall*, not the wait:**

```
Bot 'Hadrian' died on dungeon map 34: the dungeon death rule holds its corpse for 26.5 s with no resurrection in sight: no alive party member carries a resurrection spell at all (Bot.CorpseRecovery.RezReachYards = 20) before it revives at the dungeon entrance (Death.DungeonReviveAtEntrance = 1, group_can_rez = 0)
Bot 'Hadrian' came back by the dungeon death rule: it was dead for 26.5 s on map 34 and stands at the dungeon entrance (66.8, 0.8, -23.0) world_safe_loc 3599 (Death.DungeonReviveAtEntrance)
```

* `with no resurrection in sight: no alive party member carries a resurrection spell at all` — the
  **reason**, named;
* `26.5 s` = `ReleaseStallMs` 20 000 ms + the same deterministic jitter (6.5 s for this bot's guid —
  identical on all three of its deaths, which is the jitter working as designed);
* the release takes **item 214's entrance path** (`world_safe_loc 3599`) — the row's "and then it
  releases" half — **instead of** sitting out `GroupRezWaitMs` 90 000 ms, which is exactly what arm
  A's carriers bought.

**B3 is the same reason with a different corpse and a different carrier count**: a warrior died
while the only carrier was *dead*, and the line still names NoCarrier — the decision counts
**alive** carriers, so a corpse cannot buy a wait for itself.

The state behind B2 is in Part 2 of `raw-window.txt`: the scan of the four alive members at that
death (`Everard` 0/0, `Levelbot` 0/0, `Furybot` 0/0 — and `Hadrian`, the corpse, is not asked), the
`Bot 'Hadrian' DIED: killer 'Riverpaw Looter' (entry 46251, level 30), map 34 at (141.4, 85.0, -33.3) (instance)`
line, and then the hold line — the whole chain in one file.

## 4. Arm C — CarrierTooFar → the corpse **releases**

**Fixture.** The only carrier is **alive** but stands past the reach bound (`20.0`, lowered for this
arm — §1.3). Nothing else about the death differs from arm A.

| # | corpse | carrier | line's distance | bound | line's hold | released after | wall clock |
|---|---|---|---|---|---|---|---|
| C1 | `Furybot` | `Hadrian` `7328` | **57.0 yd** | 20 | 25.2 s | **25.2 s** | 07:22:50 → 07:23:15 |
| C2 | `Trailbot` | `Hadrian` `7328` | **95.0 yd** | 20 | 24.9 s | **24.9 s** | 07:23:27 → 07:23:52 |
| C3 | `Trailbot` | `Hadrian` `7328` | **24.1 yd** | 20 | 24.9 s | **24.9 s** | 07:24:53 → 07:25:17 |
| C4 | `Levelbot` | `Hadrian` `7328` | **24.1 yd** | 20 | 25.9 s | **25.9 s** | 07:25:07 → 07:25:32 |

**C1, verbatim — the distance and the bound it failed, both named:**

```
Bot 'Furybot' died on dungeon map 34: the dungeon death rule holds its corpse for 25.2 s with no resurrection in sight: the nearest carrier 'Hadrian' (resurrection 7328) stands 57.0 yd away, past Bot.CorpseRecovery.RezReachYards = 20, and a carrier that cannot reach the corpse is not worth waiting for before it revives at the dungeon entrance (Death.DungeonReviveAtEntrance = 1, group_can_rez = 0)
Bot 'Furybot' came back by the dungeon death rule: it was dead for 25.2 s on map 34 and stands at the dungeon entrance (66.8, 0.8, -23.0) world_safe_loc 3599 (Death.DungeonReviveAtEntrance)
```

* `the nearest carrier 'Hadrian' (resurrection 7328) stands 57.0 yd away, past Bot.CorpseRecovery.RezReachYards = 20`
  — **the carrier, its spell, the distance, and the bound**;
* `25.2 s` = `ReleaseStallMs` + jitter, i.e. the **release** side, `group_can_rez = 0`;
* `with no resurrection in sight` is the whole family's phrase, and this branch spells out the half
  that failed.

**The pair that makes this a control** — same run, same fight, same carrier alive, same bound, only
the distance differing:

| corpse | distance in its own line | decision | measured hold |
|---|---|---|---|
| `Furybot` (A3) | 18.7 yd | **waits** (`group_can_rez = 1`) | 95.2 s |
| `Trailbot` (C3) | 24.1 yd | **releases** (`group_can_rez = 0`) | 24.9 s |

5.4 yd apart, opposite decisions, and the two is the *bound* — not a class list and not a flat clock.

## 5. Arm D — a wiping run → the corpse **releases sooner**

**Fixture.** The run's wipe fired during the Hogger fight (`Bot.Dungeon.WipeDeaths` back at its
shipped default `3`), i.e. the run was in wipe recovery. Note what the latch caught: corpses whose
**own** decision had just bought them a full `GroupRezWaitMs`, from a carrier within a few yards.

```
Bot 'Everard' wipe detection: 3 of 5 member(s) are dead on map 34, encounter=1 (Bot.Dungeon.WipeDeaths = 3) - the run holds the pull and the party stops feeding the fight (wipe 1 of the run)
Bot 'Levelbot': the run it is in is wiping, so the corpse releases in 5.9 s instead of sitting out the 95.9 s hold its own death decision set - the wipe's cascade goes to the entrance anyway (roadmap item 251, Bot.Dungeon.WipeDeaths)
Bot 'Furybot': the run it is in is wiping, so the corpse releases in 5.2 s instead of sitting out the 95.2 s hold its own death decision set - the wipe's cascade goes to the entrance anyway (roadmap item 251, Bot.Dungeon.WipeDeaths)
Bot 'Trailbot': the run it is in is wiping, so the corpse releases in 4.9 s instead of sitting out the 94.9 s hold its own death decision set - the wipe's cascade goes to the entrance anyway (roadmap item 251, Bot.Dungeon.WipeDeaths)
```

The wipe line fires for **every** corpse whose wipe latch was still open at that tick — including
corpses that died *before* the wipe (so the branch is re-read every tick, not latched at the death):

| corpse | its own decision (arm A line, same second) | wipe branch | measured final hold | wall clock |
|---|---|---|---|---|
| `Trailbot` | 94.9 s, carrier 6.8 yd | releases in **4.9 s** | **15.3 s** (10.4 s dead before the latch + 4.9 s) | died 07:29:18, released 07:29:33 |
| `Levelbot` | 95.9 s, carrier 11.9 yd | releases in **5.9 s** | **9.3 s** (3.4 s before the latch + 5.9 s) | died 07:29:25, released 07:29:34 |
| `Furybot` | 95.2 s, carrier 10.4 yd | releases in **5.2 s** | **5.2 s** (died in the same tick as the latch) | died 07:29:28, released 07:29:33 |

**Verbatim releases** (the measured side):

```
Bot 'Trailbot' came back by the dungeon death rule: it was dead for 15.3 s on map 34 and stands at the dungeon entrance (66.8, 0.8, -23.0) world_safe_loc 3599 (Death.DungeonReviveAtEntrance)
Bot 'Levelbot' came back by the dungeon death rule: it was dead for 9.3 s on map 34 and stands at the dungeon entrance (66.8, 0.8, -23.0) world_safe_loc 3599 (Death.DungeonReviveAtEntrance)
Bot 'Furybot' came back by the dungeon death rule: it was dead for 5.2 s on map 34 and stands at the dungeon entrance (66.8, 0.8, -23.0) world_safe_loc 3599 (Death.DungeonReviveAtEntrance)
```

The arithmetic in the branch is the designed one and the log shows it: `Trailbot` had 10.4 s of its
94.9 s hold spent when the latch closed, and released `min(94.9 − 10.4, jitter 4.9) = 4.9 s` later —
i.e. **the wipe does not push a release back past the hold the corpse already had**, and does not
sit out the rest of it either. All three release at the **entrance** the cascade is going to anyway
(`world_safe_loc 3599`), never on the corpse's own 90 s wait.

## 6. The cross-instance arm (the parent's addition) — **owed, with the gates named**

The fix is in (`696f02f4de`) and its string is in the deployed binary, but **this fixture cannot
produce the shape**, and the gates are specific — do not repeat the search:

* **`.bots teleport` cannot cross an instance.** `HandleBotsTeleportCommand` builds a
  `WorldLocation` with **no** `InstanceId`, and `Player::TeleportTo` takes the same-map/no-InstanceId
  branch at `Player.cpp:1384` (`GetMapId() == loc.GetMapId() && (!loc.InstanceId || …)`) — a near
  teleport *inside the bot's current instance*. Observed live: after the one teleport this fixture
  used, `Hadrian` logs `Bot 'Hadrian' is inside instance map 34; following 'Trailbot' (the party's
  real player; guide route held)` — a line only `ResolvePartyAnchor`'s `anchor->GetMap() == me->GetMap()`
  identity test can produce, and the opposite of the `nobody to follow … holding position` a
  cross-instance member logs (item 265 §2's baseline, where the same fix's sibling check drops it).
* **LFG cannot split the group any more.** Item 0265's fix (`LFGMgr::TeleportPlayer` passing
  `InstanceId = plrg->GetInstanceId()` of the member already on the map) makes a joiner land in the
  instance of the member it is sent to; a member already on the map is refused (`Result: 6`) and
  *kept* where it is. Both paths end with one instance per run — that is the fix working.
* **There is no command to place a bot in a chosen instance id**, and the only other route (one
  member's *login* binding resolving to a second instance of map 34 while the group's run is in the
  first — 265's pre-fix shape) needs two instances of the same map to have existed for the same
  group, which the two gates above now prevent.

**What the arm would look like, and what a reader should expect when they can produce it:** the
corpse's line becomes the fix commit's own branch —
`with no resurrection in sight: its carrier 'X' (resurrection N) stands in another instance of map M (instance A vs this corpse's B), so its resurrection cannot reach this corpse however near it reads` —
with the release on `ReleaseStallMs` (and `group_can_rez = 0`), i.e. the same shape as arm C with
the **instance** as the reason instead of a distance, and never a 90 s wait bought by a carrier that
shares only the map **id**. The code path is one identity test (`member->GetMap() != corpse->GetMap()`)
placed **before** the distance test, the same test `BotAI::ResolvePartyAnchor` already makes.

## 7. Reproduction

1. `wow_stack op=status slice=rezwait251`; build with `wow_stack op=build slice=rezwait251` — the
   banner must carry `+`; confirm the strings in §0.
2. `stacks/rezwait251/configs/worldserver.conf`: `Bot.Dungeon.DungeonId = 12`,
   `QueueWithoutPlayer = 1`, `PartySize = 5`, `Bot.ChromieTime.Expansion = "cata"`,
   `Bot.Resurrect.Enabled = 0`, `Logger.bots = 2`, and the §1.3 tuning.
3. Bring the pool up as those five bots and, **per bot at every boot**, `.bots chromietime <bot> cata`
   (the DB write alone does not take: the pool reads its own timeline — the trap 247 recorded) and
   keep the monk out (`.bots chromietime Nolen off`). The queue seats
   `Trailbot Tank / Furybot, Levelbot, Everard Dps / Hadrian Healer` and teleports all five
   `Result: 0` into one instance.
4. Harvest with
   `docker logs -t --since 30m wow-rezwait251-worldserver | grep -aE "resurrects with|dungeon death rule holds|is wiping, so the corpse releases|wipe detection|came back by the dungeon death rule"`.
   **Use `docker logs`, not `logs/worldserver/Server.log`**: the server re-writes that file by its
   own rotation and older windows vanish (this slice lost two windows that way; the DEBUG scan lines
   are file-only, so snapshot the file the moment a scan matters).
5. `Bot.CorpseRecovery.RezReachYards` and `Bot.Dungeon.WipeDeaths` are read per decision, so
   `.reload config` after editing the conf moves the arms live — no restart needed.

## 8. Handed back

* **Nothing is owed for the four acceptance arms** — each is measured above: its decision line names
  the reason, and the release that follows measures the hold it bought (for arm D, the shorter hold
  the wipe bought instead). In arms A/B/C the announced and the measured hold agree to the tenth.
* **Owed: the cross-instance arm** (§6), with the three gates that stop a reader reproducing it in
  this stack. The fix itself is committed and deployed, and the string is in the binary, but this
  slice could not produce a *live* corpse/carrier pair split across two instances of map 34.
* The `Bot.Resurrect.Enabled = 0` choice keeps the two features orthogonal here: item 247's raise is
  *not* exercised in these windows (it has its own evidence in `docs/evidence/247-rez/`), so the
  holds above end in the release the item is about, never in a cast.
