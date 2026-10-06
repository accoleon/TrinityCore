# Item 346 · probe slice `p346probe` — which char-select extra does the 12.1.0.69933 client actually draw, and where?

Slice `p346probe`, branch `slice/p346probe` (created from `slice/slice346-charsel` @ `9a94b35b55`).
**No source change**: the branch carries the port under test unchanged; this slice is measurement only
(the only diff vs `9a94b35b55` is this directory).

Previous slice conclusion under test: *"gold — not observed; professions — not observed"*
(`docs/evidence/346-charsel/EVIDENCE.md`). It looked at the **list row**, the **bottom bar** and the
**hover of a list row**. It never hovered a character standing in the 3D warband camp.

## Verdict

| field | drawn? | surface | where |
|---|---|---|---|
| unread-mail badge | **YES** | character-list **row**, left edge | circular badge, gold ring + brown envelope, box x 918-955, y 362-406 for row 3 (row pitch ≈ 97 px, panel x ≈ 920-1280) |
| per-character gold | **YES** | 3D **warband-camp character card** (hover a character standing in the camp scene) | lower line of the card, coin icons + `G, S, C`, e.g. card at x 550-1000, y 390-560 for a cursor at (485,430) |
| per-character professions | **YES** | same **camp character card** | last line of the card: two small square profession icons + `Blacksmithing, Alchemy` |
| gold on the list row / bottom bar / nameplate | **NO** | — | verified by A/B |
| professions on the list row / any badge column | **NO** | — | verified by A/B (+ ablation) |
| tooltip on a list row, the crest, or the mail badge | **NO** | — | only the cursor is drawn there |

The earlier "not observed" was a **false negative**: both fields are drawn, but on the hover card of the
character in the 3D scene, a surface the earlier slice never opened. Nothing was changed in the port.

## Fixture (slice's own `characters` DB; client = game account 1)

Three bare characters, identical race (Human) / class (Warrior) / level (1) / gender, different names,
differing only in the field under test at each step (guids 1/2/3 reused from the template roster):

```sql
DELETE FROM mail WHERE receiver IN (1,2,3,4,8) OR sender IN (1,2,3,4,8);
DELETE FROM character_skills WHERE guid IN (1,2,3,4,8);
DELETE FROM characters WHERE guid IN (4,8);
UPDATE characters SET name='P_MONEY', race=1, class=1, level=1, gender=0, money=0 WHERE guid=1;
UPDATE characters SET name='P_PROF',  race=1, class=1, level=1, gender=0, money=0 WHERE guid=2;
UPDATE characters SET name='P_MAIL',  race=1, class=1, level=1, gender=0, money=0 WHERE guid=3;
INSERT INTO character_skills (guid,skill,value,max,professionSlot) VALUES (2,164,300,300,0),(2,171,300,300,1);
INSERT INTO mail (id,messageType,stationery,sender,receiver,subject,body,has_items,expire_time,deliver_time,money,cod,checked)
  VALUES (999999999,0,41,1,3,'Welcome back','Test mail',0,1795000000,1790000000,0,0,0);
```

`character_skills.skill` 164 = Blacksmithing, 171 = Alchemy (both `SkillLine.CategoryID = 11`, the
filter `CHAR_SEL_ENUM_PROFESSIONS`' handler applies).

**guid -> list row** (client display order, top to bottom): row 1 = guid 2 `P_PROF`, row 2 = guid 1
`P_MONEY`, row 3 = guid 3 `P_MAIL`. The server sends guid order; the client re-orders (same as the
earlier slice saw). All three rows were rendered — the fork's "sometimes new characters do not show"
issue did **not** bite with three characters, so nothing had to be deleted.

Zones were inherited and differ (guid1 Plaguelands: The Scarlet Enclave, guid2 The Stockade,
guid3 The Forbidden Reach). Each field A/B below is **within one character** (same name/zone/class/level
in both arms), so the zone/instance confound the parent flagged is controlled by construction; see
"The silver gauntlet" for the direct disproof of a zone-driven badge.

## Method

* `./client.sh p346probe shot` — undecorated, exactly 1280x720 at 0,0, so coordinates are exact.
* **Re-request of the list** (no new login): click `REALMS` (754,21) -> click `Trinity` (455,183) ->
  click `Okay` (730,573) -> wait ~22 s for the world socket + the char enum -> cursor parked -> shot.
* Cursor parked at **(300,650)** in every list capture unless stated, so the cursor contribution is
  constant. AE = `magick compare -metric AE`.
* Opaque UI crops are byte-stable between captures; the **3D camp scene animates**, so every full-frame
  AE is dominated by the background and is quoted only for completeness.

Noise floor (two shots of the same state, 24 s apart, cursor parked; `list-1` vs a repeat):

| crop | AE | of area |
|---|---|---|
| full frame | 4641 (0.50 %) | animated camp scene + drifting camera |
| panel `380x660+900+60` | **70.3** (0.028 %) | |
| badge box `40x44+918+362` | **1.4** | |
| row-text `200x50+955+{185,280,375}` | **0** | |
| bottom bar `300x30+960+672` | 4.1 | 3D shows through the translucent bar |

Anything above ~100 in a crop is signal.

## A. Positive control — unread-mail badge (list row)

1. `list-1-mail-badge-present.png` — fixture as above, cursor parked.
2. `DELETE FROM mail WHERE receiver=3;` -> re-request -> `list-2-mail-deleted.png`.
3. `INSERT INTO mail (... receiver=3 ...)` again -> re-request -> `list-4-mail-restored.png`.

| crop | 1 -> 2 (badge must go) | 2 -> 3 (badge must come back) |
|---|---|---|
| badge box `40x44+918+362` | **AE 177.7** (10.1 %), bbox `30x44+4+0` | **AE 182.1** (10.3 %), bbox `30x44+4+0` |
| row-text crops | 0 | 0 |
| panel `380x660+900+60` | 5971 (2.4 %, i.e. the badge + the 3D sliver) | — |
| full frame | 125311 (13.6 %, background) | 126283 (13.7 %, background) |

`badge-column-A-B-C.jpg` is the same 70x70 box at 4x for present / deleted / restored: the envelope
appears, disappears, reappears. **This validates that a per-character field change is visible in this
capture-and-diff method.** (Rows' own pixels: the badge hangs off the row's LEFT edge, over the scene.)

## B. Per-character gold

**On the list row / bottom bar — NOT drawn.** money 0 -> 1234567890 on guid 1 (`P_MONEY`, row 2):
re-request -> `list-3-money-set-on-list.png`.

| crop | AE (a1 `list-2` -> b1 `list-3`) |
|---|---|
| full frame | 11268.8 (1.22 %) — background only |
| every row-text crop, incl. row 2 (`200x50+955+280`) | **0** |
| badge boxes `60x60+905+{170,270,365}` | 0.2 – 1.4 |
| bottom bar `300x30+960+672` | 2.7 |
| whole panel `380x660+900+60` | 79.2 (= noise 70.3) |

The auto-levelled difference of the two frames is black everywhere in the UI (only the 3D figures move).
So a `Money` of 1 234 567 890 copper changes nothing on the list, the bottom bar, the nameplates or a row
tooltip.

**On the camp character card — DRAWN, exact.** Hover a character standing in the warband camp with the
seat cursor (`./client.sh p346probe move X Y`), wait ~2 s, shot. The card is cursor-anchored
(`card-P_MONEY-hover-in-scene.png`).

* money = **1234567890** (`list-…`, capture `card-P_MONEY-money-1234567890c.png`) -> card reads
  `123,456` (gold coin) `78` (silver) `90` (copper)
  — 123456*10000 + 78*100 + 90 = 1234567890, exact.
* money = **987654321** (`card-P_MONEY-money-987654321c.png`) -> `98,765  43  21`
  — 98765*10000 + 43*100 + 21 = 987654321, exact.
* at the same instant, `P_PROF` (money 0) and `P_MAIL` (money 0) cards show **no money line at all**
  (`card-P_PROF-profs-removed.png`, `card-P_PROF-profs-present.png`) -> the card is per-character.

The card is cursor-anchored, so the two card captures are at different screen positions and a single
pixel-aligned AE is not meaningful; the two exact decimal reproductions of two different DB values, plus
the per-character difference at one instant, are the evidence. Card line order: name, realm, class,
level, zone, then the money line (only when non-zero).

## C. Per-character professions

**On the list row — NOT drawn.** `P_PROF` (row 1) with 164+171 -> `DELETE FROM character_skills WHERE
guid=2;` -> re-request -> `list-c1-…` (`b1` -> `c1`):

| crop | AE |
|---|---|
| full frame | 8784.5 (0.95 %) — background |
| panel `380x660+900+60` | **79.2** (= noise) |
| badge boxes on all three rows | 1.3 – 2.4 |
| row-text crops | 0 |

The panel difference image is empty. **Ablation the other way** (give the two professions to `P_MAIL`'s
character, guid 3, and leave guid 2 bare; re-request): still no icon on any row — the badge-column
montage `badge-column-A-B-C.jpg`/the measured badge boxes show only animated background. So the
profession data does not drive any list-row decoration, in either direction.

**On the camp character card — DRAWN.** Same character `P_PROF`, cursor over its figure:

* with skills 164+171: card last line = two small square profession icons + `Blacksmithing, Alchemy`
  (`card-P_PROF-profs-present.png`);
* with the rows deleted: the card ends at `The Stockade` — no profession line at all
  (`card-P_PROF-profs-removed.png`).

Same name, same zone, same level, same class in both arms: the only DB difference is
`character_skills`. That is the professions A/B.

## D. Hover (what a tooltip shows)

Cursor parked over each target ~2 s, then shot:

| hovered | result |
|---|---|
| list row centre (rows 1/2/3, `hover-…`) | **no tooltip**. The only new UI is the hovered row's up/down reorder arrows; the silver gauntlet sprite follows the cursor |
| right-hand crest of a row | **no tooltip** |
| mail badge (936,383) | **no tooltip** — cursor gauntlet next to the badge (`cursor-gauntlet-over-mail-area.png`) |
| a character standing in the 3D camp scene | the **character card**: `P_MONEY / Trinity Realm / Warrior / Level 1 / Plaguelands: The Scarlet Enclave / 123,456 78 90` |

So no surface shows the money/professions *as a tooltip*; the card is a standalone panel drawn on hover,
not a tooltip of any list element.

## E. Other surfaces the earlier slice never opened

* `mode-dropdown.png` — the top-bar `MODE` dropdown: a banner reading **"New Game Modes Coming Soon!"**.
  No character fields.
* `campsites-panel.png` — top-bar `CAMPSITES`: a grid of campsite (background-scene) tiles
  (`Randomize From Favorites`, `Adventurer's Rest`, `Ohn'ahran Overlook`, …) with `Apply`. No character
  gold or professions.

## The "silver gauntlet/fist badge" on one row — it is the mouse cursor

The earlier slice saw a tilted silver gauntlet overlapping the name of one row (the only character whose
zone was an instance) and left it unexplained. It is **the WoW character-select cursor sprite**, not a UI
element:

* it sits at the **identical absolute pixel position** in the earlier slice's `charsel-list-4rows.png`
  and `charsel-list-single-kath.png` (same crop `120x90+1000+130` -> same sprite, despite a different row
  being listed under it in each);
* in this slice it moves exactly with the seat-cursor warp: over the row at (1090,213)
  (`cursor-gauntlet-over-row.png`) and over the `P_MAIL` row/mail area at (936,383)
  (`cursor-gauntlet-over-mail-area.png`), and it is absent from the badge-column montage because there the
  cursor was parked at (300,650);
* with the cursor parked away, the row of the instance-zone character (`P_PROF`, zone "The Stockade")
  carries **no** extra badge — so the "instance/zone badge" hypothesis is disproved, and no repetition of
  the earlier fixture (identical zones) is needed to explain it.

The other grey ornate icon on a row's right is the **Alliance faction crest** (dimmed when its row is not
selected) — it is on every row and never changes with money/professions.

## Client environment note (cost 150 s to rediscover)

`system.reg` must be patched **while the client container is stopped**: a running wineserver holds the old
`HKLM\...\CurrentVersion\CurrentBuild` in memory and rewrites `system.reg` on shutdown, discarding an
edit made underneath it (the launcher then still reports the old build and exits:
`Unsupported (End of Service) Windows version: Microsoft Windows 11, 22000`).

```
./client.sh p346probe down
# edit client-prefix/pfx/system.reg: CurrentBuild/CurrentBuildNumber = 26100 under
#   HKLM\Software\Microsoft\Windows NT\CurrentVersion  and  ...\Wow6432Node\...
./client.sh p346probe launch --no-harness
```

Per-slice runtime state, not committed.

## Captures

| file | state |
|---|---|
| `list-1-mail-badge-present.png` | money 0 (all), mail on guid 3, profs on guid 2 |
| `list-2-mail-deleted.png` | mail row deleted |
| `list-4-mail-restored.png` | mail row re-inserted (badge back) |
| `list-3-money-set-on-list.png` | guid 1 money = 1234567890, list unchanged |
| `card-P_MONEY-money-1234567890c.png` | hover card, money 1234567890 |
| `card-P_MONEY-money-987654321c.png` | hover card, money 987654321 |
| `card-P_MONEY-hover-in-scene.png` | the card in context (cursor over the camp character) |
| `card-P_PROF-profs-present.png` | hover card, skills 164+171 |
| `card-P_PROF-profs-removed.png` | hover card, `character_skills` deleted |
| `badge-column-A-B-C.jpg` | mail badge present / deleted / restored, 4x |
| `cursor-gauntlet-over-row.png`, `cursor-gauntlet-over-mail-area.png` | the gauntlet = cursor |
| `mode-dropdown.png`, `campsites-panel.png` | the other two top-bar surfaces |
