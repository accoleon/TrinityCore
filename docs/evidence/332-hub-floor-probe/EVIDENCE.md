# Item 332 — Silvermoon hub floor probe (fact-gathering only; no rows authored)

Slice `hubfloor` (branch `slice/hubfloor`), 2026-10-02/03, headless client with GM character **Amelia**
(account 1). Method and raw log lines below; every number is a client-produced value.

## Method

* The GM character starts in the Stockade (map 34). `.tele SilvermoonCityMidnight` (map 0,
  8315.89/−4616.47/18.6665) puts her in the hub; `.gm on` before probing.
* Each probe is `.go xyz <x> <y> <z>` (explicit z = 100 unless stated) — a **far teleport**, so it
  completes a tick later; the *next* command's line in
  `stacks/active/hubfloor/logs/worldserver/GM.log` prints the character's actual position at that
  moment, which is the previous probe's **landed Z**. `GM.log` flushes in bursts (~every 2–4 min), so
  the table below was assembled from successive full reads of it.
* Landed Z is the **topmost surface below the asked z** (roof / upper street / interior floor). Where
  the column was empty she was still falling at the next command — those rows read `void: fell`.
* `.go xyz <x> <y>` with the **z omitted does not move the character** in this core: two attempts on
  map 0 (and one on map 34) left her in place, and `saveall` + a `characters` read still showed the
  previous position (8457.06/−4736.67/48.5623). The `cs_go.cpp` static-height path is therefore not
  usable as a probe; always pass a z.

## 1. Roster pins (`local://332-hub-spawns.md` §2), asked z = 100

| entry | name | pin x, y | landed Z | area at the landing | verdict |
|---|---|---|---|---|---|
| 239630 | Innkeeper Jovia (pin 1) | 8459.59, −4912.53 | **66.567474** | 16645 Wayfarer's Rest | floor |
| 239630 | Innkeeper Jovia (pin 2) | 8452.11, −4918.14 | **66.42535** | 16645 Wayfarer's Rest | floor |
| 247804 | Innkeeper Delaniel | 8609.26, −5215.60 | **78.15481** | 16644 Silvermoon City Inn | floor |
| 239621 | Auctioneer Vynna | 8351.08, −4766.60 | 73.08827 | 16079 The Bazaar | floor |
| 239625 | Auctioneer Jenath | 8354.82, −4772.22 | 72.057625 | 16079 The Bazaar | floor |
| 239628 | Auctioneer Feynna (pin 1) | 8343.60, −4760.99 | 72.05968 | 16079 The Bazaar | floor |
| 239628 | Auctioneer Feynna (pin 2) | 8339.86, −4760.99 | 71.85333 | 16079 The Bazaar | floor |
| 243111 | Auctioneer Caidori (pin 1) | 8418.43, −5238.05 | 64.77604 | 16084 The Royal Exchange | floor |
| 243111 | Auctioneer Caidori (pin 2) | 8414.69, −5238.05 | 67.29636 | 16084 The Royal Exchange | floor |
| 243113 | Auctioneer Ithillan (pin 1) | 8418.43, −5226.83 | 64.77434 | 16084 The Royal Exchange | floor |
| 243113 | Auctioneer Ithillan (pin 2) | 8418.43, −5232.44 | 64.80074 | 16084 The Royal Exchange | floor |
| 243114 | Auctioneer Tandron (pin 1) | 8418.43, −5221.22 | 64.74633 | 16084 The Royal Exchange | floor |
| 243114 | Auctioneer Tandron (pin 2) | 8414.69, −5221.22 | 64.8069 | 16084 The Royal Exchange | floor |
| 239639 | Skymaster Skyles | 8440.88, −4766.60 | 49.00751 | 16079 The Bazaar | floor |
| 239664 | Ceera | 8553.13, −4760.99 | 90.22427 | 16079 The Bazaar | floor |
| 239673 | Magistrix Narinth | 8553.13, −4811.50 | 45.546204 | 16079 The Bazaar | floor |
| 240936 | Guard Captain Goldblade (pin 1) | 8459.59, −5019.17 | 66.850464 | 15969 (no subzone) | floor |
| 240936 | Guard Captain Goldblade (pin 2) | 8452.11, −5024.78 | 66.85138 | 15969 (no subzone) | floor |
| 261304 | Archmage Celindra | 8564.36, −4817.12 | 71.762436 | 16082 Murder Row | floor |
| 248629 | General Amias Bellamy (pin 1) | 8598.03, −4609.45 | 39.715294 | 16079 The Bazaar | floor |
| 248629 | General Amias Bellamy (pin 2) | 8594.29, −4615.07 | 18.751549 | 16079 The Bazaar | floor |
| 249174 | Sin'dorei Fruit Vendor (pin 1) | 8665.38, −4654.35 | 18.752056 | 16079 The Bazaar | floor |
| 249174 | Sin'dorei Fruit Vendor (pin 2) | 8657.90, −4654.35 | 18.752056 | 16079 The Bazaar | floor |
| 264056 | Disguised Decor Duel Vendor (pin 1) | 8339.86, −4216.58 | 61.41779 | 16088 Falconwing Square | floor |
| 264056 | Disguised Decor Duel Vendor (pin 2) | 8336.12, −4222.19 | 51.92501 | 16088 Falconwing Square | floor |
| 235787 | Lor'themar Theron (Sanctum pin variant) | 8452.11, −4609.45 | 48.25809 | 16333 Sanctum of Light | floor |

**No roster pin is void.** Two caveats:

* The landed Z is the **topmost** surface. At Jovia's pin the next surface down is 53.527084
  (asked z 60 → 16645 Wayfarer's Rest), and at the plaza anchor 18.751549 is the level the shipped
  TDB rows actually use — so "landed Z" at z=100 must not be pasted into a spawn row blind.
* Three pins drift a little on landing (terrain settle): Celindra landed at 8566.747/−4817.031
  (2.4 yd), and two sweep points at +0.5/1.9 yd.

### Jovia's column at forced heights (the important one)

| asked z | landed / observed | area | verdict |
|---|---|---|---|
| (omitted) | no movement at all | — | command has no effect |
| 100 | 66.567474 | 16645 Wayfarer's Rest | **floor (top surface)** |
| 60 | 53.527084 | 16645 Wayfarer's Rest | **floor (second surface)** |
| 19 | −97.749886, then −246.82387 | 15969 (no subzone) | void: fell |
| −100 | −246.82387 | 15969 (no subzone) | void: fell |
| −500 | still falling (−2150.524 at the next command) | 15969 (no subzone) | void: fell |

So the column is **not** a map hole: it has real surfaces at **66.567** and **53.527**; only below
53.5 is it open. The pin is inside subzone **16645 Wayfarer's Rest** — *not* The Bazaar (16079).
(The z −428.563904 used in the earlier `slice/hubjovia` row was a *falling* reading, not a floor —
that row should be re-authored off the 66.567/53.527 surfaces.)

## 2. Extent of the built space — plaza anchor (8272.03, −4646.76)

Anchor itself: asked 100 → **18.66685** (16079); asked 50 → **18.66645** (16079) — same surface.

| step | +x (y −4646.76) | −x (y −4646.76) | +y (x 8272.03) | −y (x 8272.03) |
|---|---|---|---|---|
| anchor | 18.66685 (16079) | 18.66685 (16079) | 18.66685 (16079) | 18.66685 (16079) |
| 20 yd | 8292.03 → 18.880898 (16079) | 8252.03 → 18.667368 (16079) | −4626.76 → 18.66685 (16079) | −4666.76 → 73.29413 (16079) |
| 40 yd | 8312.03 → 18.66685 (16079) | 8232.03 → 18.667368 (16079) | −4606.76 → 18.668394 (16079) | −4686.76 → 71.85384 (16079) |
| 60 yd | 8332.03 → 18.667368 (16079) | 8212.03 → 20.225845 (16079) | −4586.76 → 19.110254 (16079) | −4706.76 → 71.855385 (16079) |
| 80 yd | 8352.03 → 20.848625 (16333) | 8192.03 → 23.548738 (16079) | −4566.76 → 18.7808 (16079) | −4726.76 → 71.85333 (16079) |
| 100 yd | 8372.03 → 31.515068 (16333) | 8172.03 → 75.0137 (16079) | −4546.76 → 83.400856 (16079) | −4746.76 → 72.23314 (16079) |
| 120 yd | 8392.03 → 33.20037 (16333) | 8152.03 → 23.759317 (16079) | −4526.76 → 72.81213 (15969) | −4766.76 → 71.854805 (16079) |

**24/24 probes landed on floors — no voids within 120 yd in any of the four directions.**

## 3. Extent of the built space — Sanctum anchor (8457.06, −4616.67)

| step | +x (y −4616.67) | −x (y −4616.67) | +y (x 8457.06) | −y (x 8457.06) |
|---|---|---|---|---|
| 20 yd | 8477.06 → 95.01926 (16333) | 8437.06 → 95.02283 (16333) | −4596.67 → 46.429237 (16333) | −4636.67 → 46.47049 (16333) |
| 40 yd | 8497.06 → 89.77032 (16333) | 8417.06 → 89.84629 (16333) | −4576.67 → 89.85881 (16333) | −4656.67 → 89.75646 (16333) |
| 60 yd | 8517.06 → 81.663376 (16333) | 8397.06 → 81.58843 (16333) | −4556.67 → 89.6874 (16333) | −4676.67 → 87.38003 (16333) |
| 80 yd | 8537.06 → 74.3619 (16333) | 8377.06 → 74.62975 (16333) | −4536.67 → 74.60717 (16333) | −4696.67 → 74.6082 (16333) |
| 100 yd | 8557.06 → 30.617287 (16333) | 8357.06 → 30.64603 (16333) | −4516.67 → 34.141235 (16333) | −4716.67 → 44.441616 (16079) |
| 120 yd | 8577.06 → 20.820135 (16333) | 8337.06 → 20.82142 (16333) | −4496.67 → 20.844519 (16333) | −4736.67 → 48.562332 (16079) |

**24/24 landed on floors.** The Sanctum anchor column itself is at 48.383 (shipped rows) and its ring
spans 20.8–95.0.

## Verdict

Every one of the 18 roster pins (both listed variants where there are two) sits over **built
geometry** and can be placed as-is — none is a map hole; the earlier "Jovia's column is empty"
reading came from probing *below* the floor (z 19 and lower), which simply falls through. The hub is
also far larger than the two shipped clusters: from both anchors the built space extends **≥120 yd in
all eight probed directions with no voids**, so the usable radius around the plaza anchor is
≥120 yd (the sweep limit, not a boundary). The subzone ids to use are **per pin, not per district**:
Jovia 16645 Wayfarer's Rest, Delaniel 16644 Silvermoon City Inn, the auction row 16084 The Royal
Exchange, Celindra 16082 Murder Row, the decor-duel vendor 16088 Falconwing Square, Lor'themar's
Sanctum variant 16333, and only the Bazaar cluster 16079. Because `z=100` returns the *topmost*
surface, each placement still needs one z probe just below it (Jovia: 66.567 roof → 53.527 interior;
plaza anchor: 18.667 — the level the shipped rows already use).

## Raw evidence

`stacks/active/hubfloor/logs/worldserver/GM.log` — 84 lines, one per command, of the form:

```
2026-10-03_01:37:05 Command: go xyz 8459.59 -4912.53 60 [Player: Amelia (Player-1-00000002) (Account: 1) X: 8459.59 Y: -4912.53 Z: 66.567474 Map: 0 (Eastern Kingdoms) Area: 16645 (Wayfarer's Rest) Zone: Silvermoon City Selected:  (0000000000000000)]
2026-10-03_01:40:35 Command: go xyz 8414.69 -5238.05 100 [Player: Amelia (Player-1-00000002) (Account: 1) X: 8418.43 Y: -5238.05 Z: 64.77604 Map: 0 (Eastern Kingdoms) Area: 16084 (The Royal Exchange) Zone: Silvermoon City Selected:  (0000000000000000)]
2026-10-03_01:46:02 Command: gps [Player: Amelia (Player-1-00000002) (Account: 1) X: 8457.06 Y: -4736.67 Z: 48.562332 Map: 0 (Eastern Kingdoms) Area: 16079 (The Bazaar) Zone: Silvermoon City Selected:  (0000000000000000)]
```

No creature/SQL row was authored or modified in this slice.
