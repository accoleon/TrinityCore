# The Feral Druid at The Hoardmonger (Den of Nalorakk, +24)

Base: slice/i1903hr 5a9100c65a2 with slice/i1903hp b737d003fa6. Only `103_feral.dsl` rows changed; no C++, no config key. Reference: Rq8vjW6TXLaMwYPA#1, 507-270 s
(mplus-ref 26582959). Two waves of eight parties, first pull only. "Before" is i1903hp's recording (runs 4 and 5): **its build lacks i1903hr's other changes**, so
kills and deaths are not the Feral rows' alone.

## Result

Neither point is closed. The Feral's damage until the party's first death went from 190k to 199k and 202k a second (reference 227-229k). Its deaths at a
bellow are fewer (5 of 16 pulls, then 2 of 16); as the first death to the throws it is as frequent as before (4 of 16, then 5 of 16).

| | before 1 | before 2 | wave 1 (2d05df3b0b7) | wave 2 (7e0f3a4d611) |
|---|---|---|---|---|
| kills | 5 of 8 | 5 of 8 | 8 of 8 (249-274 s) | 5 of 8 (251-265 s) |
| Feral until the first death, ours / reference | 188k / 228k | 192k / 229k | 199k / 227k | 202k / 229k |
| Feral is the first death | 4 | 5 | 2 (throws 1, bellow 1) | 5 (throws 4, bellow 1) |
| global cooldowns a minute from 120 s (reference 53.6) | 47.8 | 45.8 | 48.3 | 49.3 |
| of these Shred (23.5) / Ravage (8.7) / Cat Form (0) | 17.2 / 4.6 / 2.0 | 17.2 / 4.6 / 1.4 | 18.8 / 5.1 / 0.7 | 20.1 / 5.1 / 0.7 |
| seconds a minute lost in gaps over 1.3 s from 120 s (5.2) | 11.1 | 13.6 | 11.2 | 10.0 |
| a bellow taken in Bear Form to the next damaging ability, median | 4.0 s | 4.4 s | 1.4 s | 1.5 s |

`feral-before.txt`, `feral-wave1.txt`, `feral-wave2.txt`, `feral-deaths*.txt`. Eight pulls are counts, not rates. Taken from 120 to 237 s alone the Feral did 186k (wave 1) and 178k
(wave 2) against 217k (`dps-120-237-*.txt`): fights after 120 s are not clearly better, the gain sits as much before 120 s.

## 1. Where the damage goes: no wrong spell value found

- **Damage per hit agrees.** Without critical hits and after 120 s, Shred, Ravage, Ferocious Bite, melee, Dreadful Wound and Twin Claw equal the reference or are above it, critical
  share is equal within the sample, the swing interval in reach is 0.756 s against 0.740-0.746 s (`per_hit.txt`).
- **Rip and Rake ticks are 16 and 22 percent lower**: Sabertooth 391722 (4 s after each bite) covers 64 percent of our Rip ticks, 77 percent of the reference's, since we bite less;
  and the reference stealths with Shadowmeld for a stronger Rake, which a Tauren has not.
- **Apex Predator's Craving** gives us 1.9 free bites a minute, the reference 6.1. The value is right: the stored reference Ferals got 247 free bites from 10572 Rip ticks, 2.3 percent
  (`apex_share.txt`). The reference had more enemies bleeding.
- **0 to 120 s**: the gap is Ferocious Bite (25k), Unseen Swipe, Primal Wrath and Swipe. The reference still fights the trash it carried in until about 120 s; this stage has none.
- **After 120 s**: fewer presses. Energy does not limit them: ours is at its cap at 17-43 percent of the casts, the reference's at 17 percent (`energy.txt`). Ravage comes from
  swings (6.5 percent each), so lost reach costs it twice.
- **After each bellow** the druid was thrown about 17 yd in Bear Form, pressed Cat Form and walked 2.5-4.5 s. The reference presses Skull Bash 0.5-0.6 s after the hit: it charges back
  and Fluid Form brings Cat Form. **Changed**: see below.
- **Left**: soak walks 1.5-2.3 s a minute. The reference Feral and Outlaw take none of 42 Toxic Spores applications; ours takes about one a minute with a mean walk of
  28 yd (`reference_spores.txt` has the other references). Remove Corruption 3.5 a minute against 1.5.

## 2. Bellows 6 and 7

The reference: Bear Form 0.6-0.8 s before bellows 3 to 6, Frenzied Regeneration 0.3-0.4 s after each, Barkskin on the throws at 119 and 199 s, two of five throw sets unanswered.
It uses Bear Form at one of five throw sets, so no Bear Form row for throws and no change to `ThrowWindows` is written (`defensives.txt`).

Ours had spent Frenzied Regeneration on the throws 10-17 s before the bellow at 13 of about 33 bellows from the fifth on, in about five of them with Barkskin or Survival Instincts standing.

## Changes in `103_feral.dsl`

| row | change |
|---|---|
| Frenzied Regeneration 22842, Bear Form | while Barkskin or Survival Instincts stands it is kept when the party's next raid damage is within 25 s, unless health is 20 percent or less |
| Frenzied Regeneration 22842, Cat Form | the same; also cast at a deadly periodic loss (`aura_lowest_pct <= 25`), which the projected loss refused before |
| Barkskin 22812 at periodic damage | not while Frenzied Regeneration runs |
| Skull Bash 106839, new, above the Fluid Form Rake | in Bear Form 5 to 13 yd from the boss, no raid damage within 25 s, no interrupt needed, Frenzied Regeneration not castable first |

Wave 1's Skull Bash row had no `raid_damage_ms` condition: 6 presses came between throws, and yd left Bear Form 0.5 s before the throw that killed it. In wave 2, 22 of 23 came within
1.3 s after a bellow (`skull-bash-wave*.txt`). Wave 2 also presses it at once when the global cooldown delays Frenzied Regeneration.

## Open

1. **Two throws in a row kill the Feral in Cat Form** (`feral-deaths.txt`: yd, za, zb, zc at 237-241 s, zh at 118 s). A throw takes 590-690k of 1147k. Barkskin, Survival Instincts and
   Frenzied Regeneration were all recovering; only Bear Form (about 1497k health) was free, and the Bear Form row needs Frenzied Regeneration ready. In zh the planned Barkskin
   went out 1.5 s before the throws at 73 s, none of which hit the druid. Proposed, not written: the plan orders a defensive on throws only for a member that is a target,
   or Bear Form when the projection of the next throw leaves the druid dead. Both need a wave.
2. zf (bellow 6): Frenzied Regeneration 12.5 s and then Barkskin 11.3 s before the bellow. The new condition covers only the other order; and standing Barkskin keeps Bear Form off.
3. The soak planner sends the Feral and Outlaw to mushrooms the reference leaves to the Brewmaster and Restoration. Holding a damage dealer back until its walk needs the remaining
   time would leave more to them; it adds walks to the tank.

## What the next party run must show

- Skull Bash within about 1 s of most bellows taken in Bear Form, none between throws; Cat Form presses below one a minute after 120 s.
- At a boss whose interrupts are short, Skull Bash still used as the interrupt. Only The Hoardmonger was run.
- Whether the Feral's first deaths are still the throws at 237-241 s.

## For the merge

- `103_feral.dsl`: the four rows above. `2026_12_18_01_characters_bot_rotation_generated.sql` is generated: take one side, then `compile_dsl.py --migration`.
- `configs/bots.d/bots.conf` of the slice got five keys the base reads and live's file lacks: `Bot.Dungeon.ForcesLeaveOut = 0`, `GatherMaxCreatures = 0`, `KeystoneForces = 1`,
  `OverlapPullYards = 80`, `WalkOnLeftoverSeconds = 4`. This branch adds no key.

Checks: `checks.txt`. Raw recording: `RAW-WINDOWS.md`.
