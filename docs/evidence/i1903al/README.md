# i1903al - Den of Nalorakk (map 2825) spawns, packs, patrols and abilities from pooled retail Mythic+ runs

Item 1903. Key level changes only enemy health and damage, so every logged Mythic+ run is evidence for placement and
behaviour. Sources pooled:

- Warcraft Logs, the task's per-key runs +2..+23 and the two stored references (+24 `Rq8vjW6TXLaMwYPA#1`, run 26582959;
  +25 `g1yVTahJpmx7ndZk#33`, run 27596246), plus the 30 +24 runs spawn-recon already cached
  (`build/spawn-recon/den-of-nalorakk/logs-mythic+.json`). Per run: enemy casts with resources (the caster's x/y),
  enemy damage done, interrupts, applydebuff events on enemies with resources (the enemy's x/y), and the players' melee
  swings on Frostfang / Thornclaw Gatherer / Nalorakk (amount vs unmitigatedAmount). Raw responses stay in the Warcraft
  Logs cache; `RAW-WINDOWS.md` names the derived unit dumps.
- Mythic Dungeon Tools `Midnight/DenOfNalorakk.lua` (pack lists `g`), Wowhead sightings through
  `tools/dungeon-recon place --offline` (cached), our world DB (`creature`, `creature_formations`, `smart_scripts`).

Scripts (this directory): `recon.py` (fetch + unit dump: per enemy unit its first combat event, its first own
position and the seconds between them, its casts), `positions.py` (per creature id: first-seen position clusters vs
our rows), `packs.py` (co-engagement pack links vs `creature_formations`), `abilities.py` (casts per creature and
spell vs our SmartAI/C++), `armor.py` (mitigation ratio per key). Positions: Warcraft Logs x/y are hundredths of a
yard, world_x = y/100, world_y = -x/100 (checked on The Hoardmonger: log 4246.5,-5240.9 vs spawn 4242,-5251 at the
arena centre).

## 1. Spawns, packs, patrols (The Heart of Rage)

The Heart of Rage causeway (x 4600-4990) is where our rows differ from retail. Mythic Dungeon Tools lists six packs:

| pack | retail (Mythic Dungeon Tools + positions) | ours before | evidence | fix |
|---|---|---|---|---|
| g67 | Ruthless Totemcaller + 2 Stormbound Mystic at (4619,-4894) | 11000468, 11000452, 11000493 present, no formation | Wowhead Mystic sightings within 0.6 yd of ours | formation |
| g68 | Grizzled Warbringer (rider 245148) alone | 11000483 at (4777,-4874) | first Poison Spear/Primal Echo at (4644-4652,-4860..-4900) in 9 runs (median (4646.1,-4870.5), 6 runs within 3.4 yd); Mythic Dungeon Tools puts g68 between g67 and g69 | moved to (4646.5,-4871.0) |
| g69 | Bonded Beasttamer + Loyal Saberfang + 2 Ruthless Totemcaller | Beasttamer 11000645 + Saberfang 11000643 at (4695,-4885); Totemcallers 11000642 (4701,-4923) and 11000644 (4690,-4849) on ledges at z -10 | Beasttamer's first Shoot from exactly (4740.4,-4879.3) in 8 runs (Wowhead 4741.0,-4879.1); Saberfang sightings (4747,-4880); no retail run or sighting puts a Totemcaller on the ledges (sightings cluster at (4745,-4878)) | moved to (4740.4,-4879.3) / (4746.0,-4879.7) / (4744.5,-4874.0) / (4744.5,-4884.5), formation |
| g70 | Stormbound Mystic + 2 Bonded Beasttamer + 2 Loyal Saberfang | only Mystic 11000460 | Beasttamers shoot first from (4813.2,-4865.4) in 16 runs and (4814.6,-4873.7) in 13 runs (Wowhead 4813.3,-4864.9 / 4815.2,-4873.4) | 4 spawns 12197000-12197003, formation |
| g71 | Stormbound Mystic + Bonded Beasttamer + Loyal Saberfang + 2 Ruthless Totemcaller | only Mystic 11000470 | Beasttamer first Shoot from (4854.1,-4862.6) in 27 runs (Wowhead 4854.2,-4862.1); Totemcaller sightings (4868.7,-4862.9, spread 18 yd) | 4 spawns 12197004-12197007, formation |
| g72 | Stormbound Mystic + 2 Grizzled Warbringer | 11000481, 11000482, 11000486 at (4934-4940,-4851..-4859) | see below | formation |

Per-run counts agree: at +24 each run meets 3.3 Bonded Beasttamers, 3.3 Loyal Saberfangs, 3.1 Ruthless Totemcallers
(ours had 1, 1, 3, two of the Totemcallers unreachable on ledges).

Retail pulls at +24 (raider.io kill times of run 26582959 and the Warcraft Logs first-combat times of the 30 cached
runs): g68 alone or with g69; g71 with g72; Loa Speaker Nanea; g70 last (most groups skip it until after Nanea).

## 2. Abilities

`abilities-24.tsv`: 30 +24 runs. `abilities-all.tsv`: every run pooled. See the tables below.

## 3. Armor vs key level

See below.

## 4. Check

`migrations.check` (the migration rows read back), `walk-pull-rows.txt` (the staged walk's pull rows).
