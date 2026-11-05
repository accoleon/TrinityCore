# Item 705 run 11 - 14222 Last Stand (step 115): fresh Worgen druid and hunter

Slice `slice-i705`, branch `slice/slice-i705`, base `bots` e6e57f8ac3.

## Bots
- Wfdruid / Wfhunt: `.bots quest <bot> reward` 14078..14221 + `.bots guide stage <bot> 43` (step_order 43 =
  index 112). The reward chain lifted them to L7; on the unchanged build both turned in 14222 (19:20/19:22Z)
  with no death: this staging does not reproduce the live stop, so it was dropped.
- Wgdruidb / Wghuntb: fresh (race 22, class 11 / 3, mode staged), quested naturally on the unchanged build
  e6e57f8ac316 to step 115 at L6 = the counterfactual; then carried onto the fixed boots.
- Wgdruidc / Wghuntc: fresh, quested naturally on the fixed boots (created 19:57Z).

## Root causes (each from the counterfactual's own lines)
1. **Revive point** (`BotAI.cpp` `ReviveAwayFromCamp`): one bearing straight away from the nearest hostile at
   30 yd. From the z 29.2 terrace the point falls to the street (z 10.7) and is no walk, so the bot revives
   at the corpse beside the stalker: `Wghuntb revives at the corpse: the 30 yd offset point (-1573.2, 1555.0,
   10.7) away from 'Frenzied Stalker' (entry 35627) is no walk from the corpse at z 29.2 (path type 4, length
   0 yd)` (also Wfhunt). When the one point held, it landed in the next camp: `Wghuntb revives away from the
   camp: 'Bloodfang Stalker' (entry 35229) stands 9.9 yd ... moves 30 yd to (-1514.2, 1637.6, 20.5)`.
   Fix a4b369668a: bearings 0, +-30, +-60, +-90, +-120 at 1.0/0.66/0.4 x the offset; a candidate needs a floor
   at the corpse's level, a complete pathed walk <= 2.5x the radius, and clearance from every hostile within
   offset+20 yd at least the corpse's + r/2.
2. **Hunter timeout** (`BotGearMgr.cpp`): the pre-spec gear ruleset 100003 (union of the hunter specs) allows
   TH_STAFF; Wghuntb `equipped TH_STAFF (item 66247) in slot 15: score 11.83 > 6.04` (14218 reward) over the
   gun; then `rotation spell 75 REFUSED by the core: unmapped result (34)` = SPELL_FAILED_EQUIPPED_ITEM_CLASS,
   no shot of its own landed, and `failed ... step_timeout ... interaction budget of 240000 ms spent at step
   115 (kill); guide point (-1563, 1553) is 67 yd away` (19:53:26Z unchanged build; 20:01:18Z on the
   revive-only boot). Fix 214e056a10: GetCandidateSlots gives a non-Survival hunter no melee-weapon slot;
   Evaluate scores an equipped item 0 in a slot its spec does not wield it in.
3. **Druid stall / deaths**: the druid loses single pulls on numbers (`DIED: killer 'Frenzied Stalker' (entry
   35627, level 20, level for victim 6, max hp 2404), bot max hp 438`, retreats at `5 attacker(s)`, Moonfire
   `SPELL_FAILED_NO_POWER` at 13/795 mana), and the retreat point `(-1604.7, 1558.7, 16.6)` left the terrace
   for the street; from there it cycled `drops unreachable target 'Frenzied Stalker' ... no line of sight and
   no progress for 8050 ms` (34x, one kill in 20 min; bot at (-1574.4,1545.7,16.6), stalkers at z 29.2).
   Fix 402b987383: PickRetreatPoint prefers a point whose floor is within 8 yd of the bot's height.

## Fixed build
`docs/evidence/item705-last-stand/acceptance.sh slice-i705` (since 20:07:09Z, the revive+gear boot):
```
Wgdruidb: turned_in 14222 / failed at 115 (fixed) / furthest step 1 / 0 / 130
Wghuntb: turned_in 14222 / failed at 115 (fixed) / furthest step 1 / 0 / 130
Wgdruidc: turned_in 14222 / failed at 115 (fixed) / furthest step 0 / 0 / 113
Wghuntc: turned_in 14222 / failed at 115 (fixed) / furthest step 1 / 0 / 130
fresh Worgen druid bots that turned_in 14222 (fixed)             1
fresh Worgen hunt bots that turned_in 14222 (fixed)              2
Worgen bots that turned_in 14375 (fixed, static Genn)            3
Worgen bots that turned_in 14313 (fixed, static Genn)            3
acceptance: pass
```
Key lines: `Wghuntb equipped CROSSBOW (item 54986) in slot 15: score 11.83 > 0.00`, `sold surplus item 66247`;
`Wghuntc equipped CROSSBOW (item 54986) in slot 15: score 11.83 > 6.04`; revive on the terrace floor:
`Wghuntb revives away from the camp: ... moves 20 yd at +0 deg off straight-back (candidate 10) to (-1522.7,
1584.4, 26.5) map 654, corpse z 29.1`, `Wgdruidc ... (candidate 1) to (-1607.8, 1517.0, 29.3) map 654, corpse z
29.2`. No `no walk from the corpse` line at this site on the fixed boots.

## Left
- Wgdruidc: kill done (status COMPLETE) but stuck at step 117 turn-in from 20:26Z: `ender 35566 not in range
  (guide point (-1619, 1498) is 0 yd away)` while standing on Crowley's spawn (377414, spawntimesecs 120,
  PhaseGroup 460 = phases 172/179; the bot carries 76642 = phase 179); `retrying turn-in of quest 14222
  (attempt 3)` at ~20:35Z. Crowley is not found alive at his spawn (dead to the stalker waves or chasing
  them) - not diagnosed further. Wgdruidb's 20:20:28Z `step_kills_bot` at step 117 (died 3x at Crowley's turn-in)
  is the same site.
- Next head for all three passers: step 133 14336 (turn-in), `step_kills_bot` to Forsaken Invader 34511 and
  `turnin_ender_dead` (ender 36140), Wghuntb 20:15/20:30Z, Wghuntc 20:33Z.
- Druid survival is on numbers (438 hp vs 2404, 5 attackers, mana-starved Moonfire); not changed here.
