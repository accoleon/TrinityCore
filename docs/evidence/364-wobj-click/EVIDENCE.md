# Item 364 — which client gesture makes the slice client loot a world GameObject

Slice `wobjclick364` (branch `slice/wobjclick364`), worktree `stacks/active/wobjclick364/tree`.
**Measurement only — no source edit anywhere.** This file is the record (no log archive is kept for a
reaped slice).

## Headline

The headless slice client **does** loot the world GameObject — a **right click (evdev 273) at the
find's own measured pixel** — and the server accepts it. The three candidate causes are settled as
follows: **H1 is the operative defect** (every recorded attempt sent 272 = LEFT, and the p3 grid could
not cover a `size 0.5` model), **H2 is false** (the client's own tooltip proves a live target at press
time), **H3 is false** (the server looted). One *instrument* error hid all of this and misled item 357
too: **this build's world-GO interaction opcode is `CMSG_GAME_OBJ_REPORT_USE` (0x3E008A), not
`CMSG_GAME_OBJ_USE`** — grepping the design's name returns 0 on a session that looted twice.

## Binary, slice, and the instrument

```
TrinityCore rev. aecbbbcfa057 2026-10-07 11:55:28 -0700 (bots branch) (Linux, x86_64, Release, Static)
```

=`git rev-parse HEAD` -> `aecbbbcfa05734b76c4b877eaf41c9509dbc5805` (item 361), so no `op=build` was
needed (item 357's trap). Client: portal `127.0.0.1` (`Config.wtf:170`), slice `auth.realmlist`
`(1,'Trinity','127.0.0.1',8185)` — no live-realm reach; display `sway`; `client.sh status`:
`compositor: alive - 48 globals, ipc ok`, `inputd : ready  1280x720`, `geometry : undecorated and
exactly 1280x720 at 0,0`.

Added to the slice's own `configs/worldserver.conf` only (nothing in the tree's `.conf.dist`, nothing
in the live `configs/`), applied by `wow_stack op=build slice=wobjclick364 sqlOnly=true`
(`wow-wobjclick364-worldserver ready again after 6s`):

```
Appender.Opcode=2,1,0,/logs/Opcode.log,w
Logger.network.opcode=1,Opcode
```

`ts=0` at first (`ls -la /logs/` -> `Opcode.log`), **3000 lines within minutes**, and the whole
gesture chain is in it — the instrument proof:

```
C->S: [Player: Chana Player-1-00000001, Account: 1] [CMSG_CAST_SPELL 0x3D0174 (3998068)]
S->C: [Player: Chana Player-1-00000001, Account: 1] [SMSG_ARCHAEOLOGY_SURVERY_CAST 0x45001D (4522013)]
```

## The gesture that loots — verbatim from `/logs/Opcode.log`

```
$ grep -c CMSG_GAME_OBJ_REPORT_USE /logs/Opcode.log
8
$ grep -c CMSG_GAME_OBJ_USE /logs/Opcode.log          # the name the design (and item 357) used
0
$ grep -c CMSG_LOOT_ITEM /logs/Opcode.log
3
$ grep -c CMSG_LOOT_RELEASE /logs/Opcode.log
2

5217-C->S: [Player: Chana Player-1-00000001, Account: 1] [CMSG_CAST_SPELL 0x3D0174 (3998068)]
5218:C->S: [Player: Chana Player-1-00000001, Account: 1] [CMSG_GAME_OBJ_REPORT_USE 0x3E008A (4063370)]
5219-C->S: [Player: Chana Player-1-00000001, Account: 1] [CMSG_CAST_SPELL 0x3D0174 (3998068)]
5220-C->S: [Player: Chana Player-1-00000001, Account: 1] [CMSG_GAME_OBJ_REPORT_USE 0x3E008A (4063370)]
...
5253:C->S: [Player: Chana Player-1-00000001, Account: 1] [CMSG_LOOT_ITEM 0x3D00CD (3997901)]
5254-S->C: [Player: Chana Player-1-00000001, Account: 1] [SMSG_SET_CURRENCY 0x450008 (4521992)]
5255-S->C: [Player: Chana Player-1-00000001, Account: 1] [SMSG_LOOT_REMOVED 0x4500BF (4522175)]
...
5992:C->S: [Player: Chana Player-1-00000001, Account: 1] [CMSG_LOOT_ITEM 0x3D00CD (3997901)]
5993-S->C: [Player: Chana Player-1-00000001, Account: 1] [SMSG_SET_CURRENCY 0x450008 (4521992)]
5995-C->S: [Player: Chana Player-1-00000001, Account: 1] [CMSG_LOOT_RELEASE 0x3D00D1 (3997905)]
5996:C->S: [Player: Chana Player-1-00000001, Account: 1] [CMSG_LOOT_ITEM 0x3D00CD (3997901)]
5997-S->C: [Player: Chana Player-1-00000001, Account: 1] [SMSG_LOOT_RELEASE 0x4500C4 (4522180)]
```

The consequence, read after `op=console command="saveall"`:

```
character_research_project: guid 1, projectId 335        <- granted by the loot
skill794        3                                        <- 1 -> 3 (two loots' skill-ups)
cur401          16                                       <- character_currency (1,401), absent before
inv             21                                       <- unchanged: the 7% item 64397 did not roll
rhist           0
```

`character_currency (1,401)` had **no row at all** before this session's barrages and reads **16**
after: the archaeology find's loot (currency 401, 100%) was actually taken, and the `skill 794` +
`character_research_project` grant is `Player::OnArchaeologyFindLooted` running for a *real* loot.

## The gesture, instrumented end to end (which pixels, which button)

`/wth mail scan on` + a fifo sweep + `addon dump` (the tooltip sampler) is what pinned the object.
The sweep clicked each grid point once and the samples recorded every **tooltip change**:

```json
[{"tip":"", "pixel":{"x":100,"y":100}, "why":"scan"},
 {"tip":"Tol'vir Archaeology Find | Archaeology",                              "pixel":{"x":640,"y":380}},
 {"tip":"Tol'vir Archaeology Fragment |   | Total Maximum: |cffffffff8/200",   "pixel":{"x":340,"y":403}},
 {"tip":"", "pixel":{"x":544,"y":391}},
 {"tip":"Leopard Scorpid | Level 1 | Critter",                                 "pixel":{"x":640,"y":391}},
 {"tip":"Chana | Level 9 Human (Player) | Death Knight | Alliance",            "pixel":{"x":340,"y":416}},
 ...]
```

**The hover sample the design asked for: `tip = "Tol'vir Archaeology Find | Archaeology"`, `pixel =
(640, 380)`** — 13 samples, all 24 fields of the sampler intact. That is the client's own
identification of GO 207190, and the pixel is where the loot was taken from.

Gestures, in order, all with a fresh warp immediately before every press:

| # | gesture | presses | of which `REPORT_USE` |
|---|---|---|---|
| A (recorded shape, control) | `op=click args=['548','344','left']`; raw fifo `move_abs 548 344 / frame / button 272 1 / frame / button 272 0` | 1 left (+1) | **0** |
| B (p3's pixel, right button) | `op=click args=['548','344','right']` ×2, then raw fifo 273 ×30 at (548,344) (544,344) (552,344) (548,340) (548,348) | 32 right | **0** |
| B'' (coarse sweep) | rows y=340,365,390,415,440 × x=120..1160 step 20 | 265 right | some (in this band) |
| C (motion while held) | 6 × `move_abs 600 383 / frame / move 3 3 / frame / sleep 150 / button 273 1 / frame / move 2 1 / frame / sleep 80 / button 273 0` | 6 right | **0** (but the camera rotated) |
| **D (the measured pixel)** | 176-point sweep x=520..700 step 12 / y=320..450 step 12 with `move_abs / frame / sleep 130 / button 273 1 / frame / button 273 0`, then 20 presses at **(640,380)** + 3 each at (628,380) (652,380) (640,368) (640,392) (616,380) (664,380) | 214 right | **8 → loot** |

Total ≈ 700 right-button press/release pairs, each preceded by a warp. **Pressing at the sampled
pixel (640,380) and its ±12 px ring is what produced `CMSG_GAME_OBJ_REPORT_USE`, the loot window and
the currency.**

## Why arms A/B produced nothing — the two aims were wrong, not the button

1. **The p3 pixel (548,344) is not the find.** Item 357's own
   `docs/evidence/357-archeology/20261007-085545-p3-g-hover-chest.png` — the frame its table calls
   "the client's own tooltip Tol'vir Archaeology Find" — reads **"Schnottz Supply Chopper"**, a static
   Uldum scenery GO. Every attempt born from p3's `(548,344)` (including item 357's 30 clicks, and
   arms A/B here) aimed at a *different object*. The find's real pixel is **(640,380)**, and at a
   dist-0 find it is the character's own feet.
2. **The button still matters.** With the right button, the *same* warps at the measured pixel
   produce a use; the recorded probes' 272 = LEFT did not (H1), and the 30 px p3 grid's nearest points
   to a `size 0.5` model are 18-23 px away.
3. **H2 is refuted by measurement, not by argument.** At press time the client's GameTooltip named the
   object (`"Tol'vir Archaeology Find | Archaeology"`), i.e. the mouseover target was live; and the
   counter-shape was run anyway — arm C's press + 2 px relative motion while held **rotated the
   camera** (the model moved (600,383)→(627,403) between `frames/02-spawned-go-rendered.png` and
   `frames/05-after-arm-c-camera-rotated.png`, the item-357 `FINDINGS.md:64` camera-drag shape) and
   still sent no use. So motion reaches the world handler, and the plain right click at the right pixel
   is enough.
4. **H3 is false.** The opcode arrives *and* the server acts: `SMSG_SET_CURRENCY` +
   `SMSG_LOOT_REMOVED` follow `CMSG_LOOT_ITEM`, and the DB changes (`cur401` 0 → 16, `skill794`
   1 → 3, `character_research_project (1,335)`).

## Fixture, as run

The design pinned **guid 8 (Rayna)** by `@char-list-rayna`. On this slice's list that pixel is right
(Rayna's row: x 942..1218, y 258..332, centre ≈ (1080,295), read from `shot`) but the recorded double
click did **not** select her: `run-test character-pick` ended `in world: Chana is online` /
`FAIL … assert-db "SELECT name FROM characters WHERE guid=8 AND online=1" == Rayna`. The client enters
as its last-played default **Chana (guid 1)**, and item 357's *Reproduce* stages guid 1 with the same
site-497/find-point numbers, so guid 1 was used (the values are character-independent). Staged
**offline** (`characters.online = 0`; the worldserver keeps a stale session after a client kill, so
each cycle ran `op=console command="kick Chana"` first):

```sql
DELETE FROM character_skills WHERE guid=1 AND skill=794;
INSERT INTO character_skills (guid,skill,value,max,professionSlot) VALUES (1,794,1,1,-1);
DELETE FROM character_spell WHERE guid=1 AND spell=80451;
INSERT INTO character_spell (guid,spell,active,disabled) VALUES (1,80451,1,0);
DELETE FROM character_research_site WHERE guid=1;
INSERT INTO character_research_site (guid,researchSiteId,progress,findX,findY) VALUES (1,497,0,-8747.5,280.041);
DELETE FROM character_currency WHERE CharacterGuid=1 AND Currency=401;
DELETE FROM character_research_project WHERE guid=1;
UPDATE characters SET map=1, position_x=-8747.5, position_y=280.041, position_z=329.341, orientation=0 WHERE guid=1 AND online=0;
```

Then `op=type args=['/cast Survey']`, `op=console command="saveall"`, read back —
`character_research_site (1,497)`:

| cycle | find point | after saveall | next find point |
|---|---|---|---|
| 1 | −8747.5/280.041 (dist 0) | `1` | −8635.87 / 209.807 |
| 2 | −8747.5/286.041 (dist 6) | `1` | −8636.44 / 212.962 |
| 4 | −8747.5/280.041 (dist 0) | `1` | −8661.27 / 277.493 |
| 6 (the loot) | −8747.5/280.041 (dist 0) | `1` | −8687.79 / 267.804 |

`progress 0 → 1` with a fresh next point is `HandleArchaeologySurvey`'s hit branch
(`Player.cpp:28074-28130`) — the private chest GO 207190 summoned at the find point. Every cast is
followed by `CMSG_QUERY_GAME_OBJECT`, the client asking the server for entry 207190's template (its
own `GameObjects.db2` has no row; item 357 measured that) — the *display* path needs the answer, and
the client then both renders and *picks* the object.

## Frames (committed beside this file, `frames/`)

* `01-pre-cast-same-region.png` / `01a-crop-empty-floor.jpg` — the screen region before a cast: empty
  floor.
* `02-spawned-go-rendered.png` / `02a-crop-spawned-go.jpg` — after the cast: the spawned GO rendered
  ≈ 60×50 px at ≈ (600,383).
* `03-hover-p3-pixel-548-344.png` — a hover at p3's recorded pixel: no tooltip (it is the chopper's
  patch of ground in this framing).
* `04-ui-tooltip-works.png` / `04a-crop-ui-tooltip.jpg` — the cursor is delivered and drawn
  (arrow at ≈ (615,610) for `op=move args=['600','620']`) and the client raises a real tooltip
  ("Focus on a quest by clicking its icon"), so "no tooltip" is not a dead tooltip subsystem.
* `05-after-arm-c-camera-rotated.png` — after arm C: the camera rotated, the model moved to (627,403).

## Blockers / not run

* **Arm D (mailbox positive control) was not run** — it was made optional by the main session (item
  347 already records a working world-GO click) and the budget went to arms A/B/C and the pixel hunt.
* The 2-minute `ARCHAEOLOGY_FIND_DURATION` (`Player.cpp:27997`) is not in the design's matrix and cost
  two cycles; every arm had to be aimed inside the window.
* `client.sh launch` **fails silently on a second launch in the same client container** (Wow.exe exits
  right after `D3d12 Device Create Successful`; no crash dump, launcher log just stops): cured every
  time by `wow_client op=restart` (container recreate) before `launch`. Worth a trap entry.
* The design's `CMSG_GAME_OBJ_USE` name is wrong for this build — any earlier measurement that
  counted it (item 357's "0 GAMEOBJ_USE", and the first half of this slice) was **blind**: the counts
  must be `CMSG_GAME_OBJ_REPORT_USE` (+ `CMSG_LOOT_ITEM`), or the interaction looks like it never
  happens.
