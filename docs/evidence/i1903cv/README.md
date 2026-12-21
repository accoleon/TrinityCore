# i1903cv: Keen-Eyed Striker Razor Dive target rule, Restoration self-heal, Spiritwalker's Grace (item 1903)

Base: bots 2c7dd28f540 (i1903ct landed), linear. Staging: i1903ct's `den-key24.stage` / `den-key2.stage` as is (copies
here), fresh suffixes, ten +24 parties and one +2 copy per wave, each wave 25 min, no GM command. Reference: mplus-ref
26582959 (Warcraft Logs Rq8vjW6TXLaMwYPA#1), first stand at fight 31.0 s. Before = i1903cr wave B (run 4, 18 +24
parties on bots e8281b309cb, the archive `$RUNTIME_ROOT/evidence/i1903cr/bots-events-final.sqlite.zst`), files `cr-wB-*`.

| wave | run_id | binary | Razor Dive pick | +24 | +2 |
|---|---|---|---|---|---|
| 1 | 5 | 20ab96c8987 | the instance's players in 50 yd and sight other than the Striker's victim; not bleeding; previous kept 27% | qa-qj | qk |
| 2 | 6 | e3951438f58 | + a player another jumping Striker (motion type) holds as victim counts as bleeding (did not catch the jump) | ra-rj | rk |
| 3 | 7 | 62cb3663edb | + another Striker's dive within 2 s marks its victim (a dive-time counter) | sa-sj | sk |

The Restoration rows (a073130f3eb) are in every wave. Wave 3 booted with the slice conf's `Bot.Heal.SpotDistance = 10`,
which has no effect at a guide stand (below) and is reverted.

Readers (this directory): `ref_dive_rule.py` (every stored Den of Nalorakk Mythic+ reference: per dive the Striker, victim,
role, health, own melee target, distance and its rank), `ref_self.py` (reference shaman's health, casts with own health,
Healing Wave hits, buffs over the first stand), `ref_heal_picks.py` (its Healing Wave / Chain Heal / Riptide / Unleash
Life picks over route pulls 1-10 by own-health band), `ours_self.py`, `ours_dives.py` (Server.log picks), `ours_dive_share.py`,
`ours_stand.py` (alive at +15/+30/+32/+60 s, Spiritwalker's Grace times), `ours_spot.py` (healer-tank distance);
i1903cn's `selfheal.py` and i1903co's `route.py` as there. `mplus-compare/{cr-wB,w1,w2,w3}-{healer,survival}.txt`:
`mplus-compare healer|survival --ref 26582959 --window gather:1`.

## Razor Dive on retail (`ref-dive-rule.txt`, 24 stored references, +3..+25, 491 dives)

- **Never a player already bleeding from Razor Dive 1238439 (10 s)**: the victim carries no Razor Dive bleed 483 of 491
  times while another player bleeds in 233 of them; two Strikers' dives within 5 s land on one player 4 of 197 times
  (independent random picks: 26%).
- **Not the Striker's own target**: the tank (its melee target 394 of 399 known) takes 7 dives (1%); victims are damage
  dealers 71%, healers 27% (random among four: 25%); no caster or healer preference.
- **Not by distance**: the victim's distance rank among the players is uniform (105/92/97/88/107 nearest to farthest),
  median 7.5 yd, 254 of 491 under 8 yd, up to 54.6 yd; health before the hit 88-100% (not the lowest member).
- **Sticky**: consecutive dives of one Striker hit the same player 119 of 283 (42%); bleed exclusion alone gives 26%
  (Monte Carlo over the logged dive times and players), with a 27% keep of a valid previous victim 41%. The reference's
  first stand (Striker 10.1 on the shaman four times, 11 of 15 same) is one draw of this rule; the healer's 36% share there
  is above the 27% pooled.
- The boss-mod, Wowhead and Mythic Dungeon Tools notes were not read this run (time went to the logs, which decide it).

Implemented in `spell_den_of_nalorakk_razor_dive` (OnPrecast replaces the SmartAI target): the candidates are the
instance's players within 50 yd and sight other than the Striker's victim, alive and attackable; the ones bleeding, or
dived by another Striker in the last 2 s, only when no other is left; the previous victim (the Striker's SmartScript
stored-target list 1238440, its dive time in the counter 1238440: state of the creature, gone with it) kept at 27%.

| ours (Server.log picks) | retail | w1 | w2 | w3 |
|---|---|---|---|---|
| dives | 491 | 158 | 184 | 175 |
| healer / damage dealers / tank | 27 / 71 / 1% | 22 / 75 / 3% | 17 / 78 / 5% | 30 / 67 / 3% |
| same victim, consecutive dives of one Striker | 42% | 49% | 43% | 36% |
| two Strikers within 5 s on one player | 2% | 16% | 20% | 10% |

Wave 3's 7 cross cases: 5 picks had no other player in reach (`0 clean`, a gather with one tagger near the Striker), one
was 3.5 s after a dive whose bleed never landed (dodged), one 4.5 s with both candidates bleeding.

## The healer at the first stand (32 s from the stand)

| | reference | before (cr wB) | w1 | w2 | w3 |
|---|---|---|---|---|---|
| healer health median / share of readings under 70% | 68% / 0.57 | 93% / 0.23 | 92% / 0.20 | 97% / 0.15 | 92% / 0.15 |
| damage taken by the healer, k/s alive | 269 | 127 | 137 | 103 | 111 |
| of it Razor Dive / Feast of Misery 1238725, k/s | ~208 / - | 57 / 29 | 35 / 39 | 26 / 40 | 56 / 31 |
| self heal, k/s alive (`selfheal.py`) | 226 | 84 | 88 | 79 | 79 |
| self heal / damage taken | 0.84 | 0.66 | 0.64 | 0.77 | 0.71 |
| Healing Wave on itself, k/s | 59 | 8.0 | 3.6 | 4.8 | 6.5 |
| Healing Wave casts self / other | 5 / 2 | 4 / 52 (18 parties) | 3 / 17 | 1 / 29 | 1 / 25 |
| healer share of the Razor Dive damage / dives (`ours_dive_share.py`) | 36% (32 s), 27% of dives pooled | 26 / 23% | 28 / 21% | 15 / 15% | 30 / 27% |
| healer alive at +32 / +60 s | yes / yes | 3/18 / 1/18 | 4/10 / 0/10 | 7/10 / 0/10 | 6/10 / 2/10 |
| members alive at +15 / +30 / +60 s (mean of 5) | 5 / 5 / 5 | 4.6 / 1.8 / 0.5 | 3.8 / 2.1 / 0.0 | 4.7 / 3.6 / 0.4 | 4.7 / 3.9 / 1.2 |
| Spiritwalker's Grace from the stand, s | +11.0 | +0.3..+3.9 (16 of 18) | -2.9..+28.0 (6 of 10) | -4.7..+26.7 (8 of 10) | -5.0..+28.3 (6 of 10) |
| healer-tank distance, median of party medians | 9.6 yd | 19.6 | 17.1 | 20.4 | 22.0 |
| heal share on itself / damage dealers (mplus-compare healer) | 0.61 / 0.23 | 0.32 / 0.43 | 0.34 / 0.47 | 0.29 / 0.46 | 0.33 / 0.45 |
| route pull 10 with no wipe (+24) | yes | none | none (10/10 wipe at route pull 1) | none | none |
| +2 copy | - | - | qk route pull 26, no wipe | rk route pull 26, no wipe | sk route pull 26, no wipe |

Why the reference heals itself 2.9x more: it is hurt. It stands at 68% (min 20%) through the stand and takes 269k/s, of
it ~208k/s Razor Dive (Striker 10.1 on it four times); ours stands at 92-97% and takes 103-137k/s. Its own Healing Waves
land at 59-87% of its health (`ref-self-32.txt`), non-crit 266-270k, crit 459-556k; ours on itself raw 380-491k median,
so the per-hit amount is not short. Our healer does not die of a slow bleed it fails to heal: in its last 4 s it loses
1.0-2.0 M (`w123-deaths.txt`, `ours_deaths.py`), mostly Feast of Misery (Spirit of Hunger, 0.4-1.0 M) and the pack's melee after
the tank has died; Razor Dive stacks of two or three Strikers on it were the other half before (0.8-1.5 M in 4 s, before),
which the bleed exclusion removes.

Checked and not the cause:
- the self-first band: the self rows now also fire at 70% own health and yield only to a member at 35% (was 50%); at
  92-97% median health they rarely apply (self picks 8-10 per wave);
- the projection of its own bleeds: the self picks' projected health is 33-82% median (the bleed ticks count);
- cast interruptions: 74 Rotten Ground hazard steps in 10 parties in 32 s, 10 cancelled casts (Chain Lightning) in w2;
- Ancestral Awakening on others: 9-10 of 31-34 on itself, 0.34-0.44 per Healing Wave/Riptide heal (i1903cn's 0.8 s delay);
- Earth Shield on itself 2.5-3.7k/s against 6k/s (present); Healing Stream 4.4-6.8 vs 14, Healing Rain 3.3-3.8 vs 15
  k/s: the reference stands 9.6 yd from the tank inside its Healing Rain, ours 17-22 yd. The guide stand places the
  healer (`encounter walk`, the controller's stand position), not `healer_spot`: no `healer_spot` posture in any stand
  window, so `Bot.Heal.SpotDistance` 10 changed nothing and is reverted. The stand position is the tank's stand code
  (i1903cu's area).

Spiritwalker's Grace on retail (`ref_heal_picks.py` window, 5 casts in route pulls 1-10): each while walking at 33-76% of
its own health (4 of 5 at 59% or less), a heal on itself 0.2-0.4 s after. The row now casts it while walking at 60% own
health or a member at 40%, in or out of a stand: 6-8 of 10 parties, most in the gather's walk before the stand
(-5.0..-0.3 s), some at +5..+28 s; before it fired at the stand's first step (+0.3..+3.9 s).

## Still open

- Every +24 party wipes at route pull 1 (the tank alive at +60 s 1-2 of 9-10); route pull 10 is reached only after wipe
  recovery. The tank's death and Spirit of Hunger's Feast of Misery (the healer's largest damage at its death) belong to
  i1903cu (kick planner, stand) and i1903ct (Brewmaster).
- The healer's stand position (17-22 yd from the tank against 9.6) keeps it out of its own Healing Rain.
- Proactive heals 0.47-0.56 against 0.20: the projections are borne out by the damage that lands (mplus-compare healer's
  projection table), so the picks are early, not wrong.
