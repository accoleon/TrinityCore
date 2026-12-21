# i1903ck: tank and damage dealer facing over cone and line abilities at the +24 first stand (item 1903)

Base: bots d4cfa71404e (i1903ch on bots). Staging: i1903ch's `den-key24.stage` / `den-key2.stage` as is (copies here), fresh
suffixes, no GM command. Reference: Warcraft Logs Rq8vjW6TXLaMwYPA#1, first stand at fight 31.0 s, window 31-63 s.
Before = i1903ch waves 1-2 (run 5 pa-ph, run 6 qa-qh) from `$RUNTIME_ROOT/evidence/i1903ch/bots-events-final.sqlite.zst`.

| wave | run_id | build | +24 | +2 |
|---|---|---|---|---|
| 1 | 2 | 28962aed05f: cast-time cone turns and the scorer; the held facing not yet effective | sa-sh (sf wiped in the gather) | si |
| 2 | 3 | cf415161ffb: + the combat facing controller holds the tank's pack facing | ta-th (tf, tg wiped in the gather) | ti |
| 3 | 3 | cf415161ffb (same as wave 2; staged after wave 2 without a restart) | ua-uh | ui |

Readers (this directory): `ref_hits.py FROM TO` (reference hits per cast; imports `docs/evidence/i1903-survival24/wcl.py`
of the root repo), `ours_hits.py DB RUN WINDOW_S SUFFIX...` (hits per cast, `Combat.facing.cone` rows, the tank's swings
from behind, from the first stand; a stand after a wipe is skipped), `ours_survival.py DB RUN WINDOW_S SUFFIX...` (deaths at
the stand, first wipe, top route pull); i1903ch's `ours_self.py` (self heals). audit24 (`docs/evidence/i1903-audit24/` of
the root repo) per wave in `audit-w*/`. Outputs: `ref-stand32.txt`, `ch-w1-stand32.txt`, `ch-w2-stand32.txt`,
`w*-stand32.txt`, `w*-survival.txt`, `w*-self-*.txt`.

## Shapes (DB2)

| ability | shape | source |
|---|---|---|
| Breath of Fire 115181 | cone 90 degrees, 12 yd (TARGET_UNIT_CONE_CASTER_TO_DEST_ENEMY, radius index 32) | SpellEffect, SpellTargetRestrictions ConeDegrees 90 |
| Overwhelming Force 452333 | a line ahead of the monk, width the monk's combat reach (1.5 yd), length 10 yd (range index 7) + reach; the Tiger Palm or Blackout Kick target is always struck | spell_monk.cpp TriggerOverwhelmingForce |
| Keg Smash 121253 | 8 yd around the target (TARGET_DEST_TARGET_ENEMY + TARGET_UNIT_DEST_AREA_ENEMY, radius index 14) | radial at the target, no facing |
| Harmonic Surge 1271011 | EFFECT_1: 12 yd around the Tiger Palm target (radius index 32) | radial at the target, no facing |
| Cleave 845 | cone 102 degrees, 8 yd | ConeDegrees 102 |
| Ravage 441591 | cone 110 degrees, 8 yd | ConeDegrees 110 |
| Bladestorm 50622, Swipe, Blade Flurry | radial | - |

## Cause

1. **The tank never held a pack facing.** `BotAI::UpdateCombatFacing`'s standing branch set the orientation to the victim's
   bearing every update, so `TankPackFacing`'s turn (made only inside `FaceForAction`) lasted until the next update.
   Wave 1 shows it: 381 `Combat.facing.pack_turn` rows, identical turns repeated each second, swings from behind 14%.
2. **`FaceConePack` kept the target inside the shape**: Overwhelming Force (which strikes its target regardless) and Breath
   of Fire (no unit target) could turn only half a cone or a line width off the victim.
3. **The scoring knew no shapes**: `TankPackFacing` and `TankStepBack` counted attackers in the front half only.

## Fix

- `BotPackFacing` (BotTankFacing.h): a facing's score = per cone/line shape, its damage weight per enemy struck
  (`BotConeFacing::Hit` within the radius) + 1 per attacker in melee reach in the front half. `Best` searches the window
  in 2.5-degree steps, ties to the nearest of the current facing. Offline tests in `tests/game/BotTankFacing.cpp`.
- `FaceConePack` records each cone/line ability the bot casts (shape + weight = its damage effects' AP/SP coefficients;
  Overwhelming Force = its talent percent of the Tiger Palm or Blackout Kick coefficient) in `_packShapes`; it turns
  before the cast to the facing that strikes the most, a unit target kept in the front half only (free turn when
  untargeted), a tank's attackers in front counting 0.25 each; the turn needs a gain of 0.75. The `Combat.facing.cone`
  row adds `free_best` (most struck at any facing), `melee_front_before/after`, `targeted`, `weight`.
- `TankPackFacing`: the tank's shapes of the last 30 s, weights summing to 1, + 1 per attacker in front; enemies are every
  hostile unit in combat within the largest radius; window = the victim's swing arc (melee) or the front half; the
  current facing is held while it scores within 0.5 of the best. Writes `Combat.facing.pack_turn` on a turn of 10+
  degrees (once a second at most).
- `UpdateCombatFacing` (standing): the tank holds `TankPackFacing` (and `CleaveFacing`) instead of the victim's bearing.
- `TankStepBack`: step spots scored with the same scorer (gain 2.0, as the former two more in front); the
  `step_back` row adds `score_before/after`, `shapes`.
- The damage dealers get the cast-time turn through the same `FaceConePack` (Arms Cleave, Feral Ravage).

## Results at the first stand (32 s from the stand, cut at the tank's death)

Hits per cast, distinct creatures struck within 250 ms (`*-stand32.txt`; reference `ref-stand32.txt`, 31-63 s):

| ability | reference | ch w1 | ch w2 | ck w1 (turns only) | ck w2 | ck w3 | ck w2+w3 |
|---|---|---|---|---|---|---|---|
| Breath of Fire (cone) | 14.0 | 11.0 | 11.4 | 11.5 | 12.8 | 12.5 | **12.6** |
| Harmonic Surge per Tiger Palm (12 yd at the target) | 15.3 | 9.0 | 10.8 | 9.1 | 11.4 | 10.9 | **11.2** |
| Harmonic Surge per cast | 15.3 | 11.2 | 11.4 | 9.6 | 12.3 | 12.9 | **12.6** |
| Overwhelming Force (line) | 11.5 | 10.1 | 10.0 | 9.9 | 11.3 | 11.6 | **11.4** |
| Keg Smash (8 yd at the target) | 12.7 | 9.9 | 10.2 | 9.8 | 11.1 | 10.6 | **10.9** |
| Arms Cleave (cone) | 12.4 | 7.4 | 9.0 | 9.3 | 10.8 | 11.7 | **11.2** |
| Arms Bladestorm (radial) | 14.7 | 6.6 | 8.1 | 10.4 | 11.4 | 14.5 | **12.8** |
| Feral Swipe / Unseen Swipe (radial) | 14.0 / 15.7 | 9.7 / 11.5 | 12.2 / 13.5 | 10.8 / 12.6 | 10.7 / 13.8 | 11.0 / 15.2 | 10.8 / 14.5 |
| Outlaw Blade Flurry (radial) | 7.5 | 6.9 | 7.9 | 8.7 | 9.8 | 10.9 | 10.3 |
| tank swings from behind | 2% (3/184) | 8% (49/619) | 12% (72/605) | 14% (125/910) | 6% (60/928) | 8% (76/1000) | **7% (136/1928)** |

Facing at each cone/line cast (`Combat.facing.cone`: creatures within the shape's radius, struck at the facing held
before the cast, after the cast's turn, and the most any facing strikes):

| ability | ch w2: radius / before / after | ck w2+w3: radius / before / after / any facing |
|---|---|---|
| Breath of Fire | 13.3 / 9.4 / 10.8 | 13.4 / 12.1 / 12.9 / 12.9 |
| Overwhelming Force from Tiger Palm | 12.8 / 9.1 / 10.9 | 13.0 / 11.6 / 12.2 / 12.5 |
| Overwhelming Force from Blackout Kick | 12.3 / 9.7 / 10.8 | 12.8 / 11.5 / 12.1 / 12.3 |
| Arms Cleave | 11.9 / 8.9 / 10.8 | 12.3 / 10.8 / 12.1 / 12.1 |
| Feral Ravage | 14.2 / 13.2 / 14.1 | 14.4 / 13.1 / 14.1 / 14.3 |

The held facing now strikes 12.1 of the 13.4 creatures in Breath of Fire's radius before any turn (ch 9.4), and the cast
turn reaches the best facing there is (12.9 = any facing). What is left to the reference's 14 is the pack inside 12 yd
(13.4 against ~17), and the same for the radial abilities (Keg Smash 10.9 against 12.7): the pack's compactness, not the
facing.

Tank self heals (i1903ch's `ours_self.py`, pooled per tank-alive second; `*-self-*.txt`):

| | reference (i1903ch) | ch w1 | ch w2 | ck w2+w3 |
|---|---|---|---|---|
| Vital Flame 1263408, 32 s | - | 48.2k/s (33.0/s) | 51.8k/s (30.5/s) | **56.2k/s (36.5/s)** |
| Celestial Fortune 216521, 32 s | - | 47.0k/s | 43.7k/s | 42.6k/s |
| Vital Flame, first 10 s | 56.3k/s | 29.3k/s | 37.9k/s | 29.4k/s |
| Celestial Fortune, first 10 s | 62.3k/s | 32.4k/s | 41.4k/s | 29.7k/s |

Survival (`*-survival.txt`; deaths within 32 s of the first stand):

| | ch w1+w2 | ck w2+w3 |
|---|---|---|
| +24 parties that stood (first stand, no wipe before) | 12 | 14 (tf, tg wiped in the gather) |
| tank dead within 32 s | 6 of 12 (4.9-31.2 s) | 3 of 14 (uc 10.0, ug 0.7 - it entered the stand dying, uh 19.2) |
| party wiped within 32 s | 7 of 12 | 5 of 14 |
| route pull 10 with no wipe (+24) | none | none; th (14) and tf (13) reached it after a wipe and run-back |
| +2 copy | pi, qi alive | ti alive, route pull 19, no wipe; ui alive at route pull 5 when the stack went down |
| audit24 party ratio (/cs) | 0.49 / 0.50 | 0.67 (w2), **0.79** (w2+w3, 16 parties, `audit-w23/`) |
| audit24 Brewmaster ratio (/cs) | 0.73 / 0.68 | 0.69 (w2), 0.75 (w2+w3) |

In wave 2 no tank died in the stand's 32 s; the first death there is the Restoration Shaman at 29-30 s in tc, td, te
(last 6 s: Keen-Eyed Striker periodic 1238439 1.0-1.8M, Spirit of Hunger 1238725 0.4-1.0M), and those parties wipe at
+34 to +46 s.

## Still open

- **Pack compactness.** Every ability, cone or radial, is short of the reference by about the same 1.5-3 creatures: the
  pack within 12 yd of the tank is 13.4 against the reference's ~17 (gather.md (a): our stack forms later and looser).
  The facing gains are spent; the rest is the gather (sibling and earlier runs' area).
- **Keg Smash and Harmonic Surge are radial at their target** (8 and 12 yd): their count depends on which creature the
  rotation targets, not on facing. A target pick by creatures within the radius is a rotation-layer change, not made here.
- **The tank turns often**: `Combat.facing.pack_turn` 208 turns of 10+ degrees over 14 stands (mean 58 degrees, each
  gaining 1.6 attackers in front and 6.2 Breath of Fire strikes), about one every 2 s, against the reference's steady
  facing with one turn. Turns follow the victim's window (target swaps move it) and moves (a path turns the tank along
  it); swings from behind are 7% against 2%.
- **Step back**: 22 `step_back` steps in 14 stands; the reference's single 5-10 yd step to bring an arriving group in
  front is not modelled beyond the scored step.
- The healer's death at ~30 s (Keen-Eyed Striker periodic) and the gather wipes (tf, tg, sf) are outside this layer.
