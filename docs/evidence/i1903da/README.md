# i1903da: cast rate at the +24 first stand (item 1903)

Base: bots 52548543a1a (i1903cx landed), linear. Staging: `../i1903cx/den-key24.stage` / `den-key2.stage` as is, fresh
suffixes per wave, nine +24 parties and one +2 copy per wave, no GM command. Reference: mplus-ref 26582959 (Warcraft Logs
Rq8vjW6TXLaMwYPA#1, +24). Baseline: i1903cx wave 5 (telemetry run 8 of `$RUNTIME_ROOT/evidence/i1903cx/bots-events-final.sqlite.zst`),
the same code as the base. Telemetry of this run: one archive, `RAW-WINDOWS.md`.

| set | run_id | build | parties | window |
|---|---|---|---|---|
| `base/` | i1903cx run 8 | bots 52548543a1a | ua-ui +24, uj +2 | 25 min |
| `wave1/` | 2 | 66a8dd34c54: dispels, Feral, Arms, Restoration, lust from the guide chain (only at a kinded stand) | va-vi, vj | 25 min |
| `wave2/` | 3 | 5338641c1cb: + lust at the stand of no kind | wa-wi, wj | 25 min |
| `wave3/` | 4 | f75da1a6c52: + Feral Primal Wrath refresh-only in Incarnation | xa-xi, xj | 25 min |

Readers (this directory): `ref_casts.py` (the reference players' casts with Warcraft Logs classResources: Energy, combo
points, Rage, mana at each cast; output `ref-casts.txt`, fight 28-62 s), `stand_casts.py` (each member's casts at the first
stand with power before the cast, distance, and what the bot logged in each gap of 1.6 s or more; `*/casts-XX.txt`),
`dispels.py` (Insatiable Hunger 1238801 landings and the dispels in the 30 s after each, by spec), `lust.py` (Bloodlust
against the first stand), `stand.py` (i1903cy's: kills, members alive, Effigies), `capacity.py` (i1903cx's: wipes and
route pull at 25 min), `summarize.py` (the tables below from `census-stand{15,30}.txt` and `audit-stand{15,30}.txt`).
`mplus-compare census|audit --window gather:1 --after 15|30` and `gather --after 30` per set.

## Changes (commits 66a8dd34c54, 5338641c1cb, f75da1a6c52)

- **Keystone lust at the trimmed first stand** (`BotRotationMgr::PlanLustOrders`, `BotRotationMgrResourceOrders.cpp`;
  `BotDungeonMgr::PullChainSpawns`). The guide lusts on route pull 7 (the reference's Bloodlust at 34.3 s, +3.3 s into its
  first stand). Since i1903cx the capacity lane trims chain 12 to route pulls 1-4 and pack 8.1, which leaves route pull 7
  out of `ChainOrder`, and such a trimmed gather is fought at a stand of no kind (`stand` row `kind: wait`, no `StandAtMs`).
  The baseline lusted inside the first 30 s of the first stand in 1 of 10 parties (`base/lust.txt`): the others lusted
  when the Spirit of Hunger joined later. Now the stand lusts when the guide chain (`bot_dungeon_pull_chain`) holds a `lust`
  route pull, also at a stand of no kind (once the puller stops for the pack, or while the party fights the gathered pack).
  Wave 3: 10 of 10 parties, +3.1..+5.7 s (`wave3/lust.txt`).
- **Dispels: the healer owns the need first** (`BotDispelPlan::PlanDispels`, `Config::HealerFirstMs` = 15 s). While a living,
  acting healer of the bearer's party has a dispel spell for the type (ready or not, in reach or not), no other member is
  ordered for that need for 15 s from when it was first seen. Reference (`wcl-ref events --ability 77130,2782,1238801`): the
  first landing (42.6 s, all five members), Purify Spirit on itself at +1.2 s; the second (162.3 s), Purify Spirit on the
  Arms +1.1 s, the Brewmaster +13.1 s, itself +30.9 s; the Feral's only Remove Corruption on Insatiable Hunger is on itself
  20.2 s after the third landing. Test `tests/game/BotDispelOrders.cpp` updated (not run: the slice builder has
  `BUILD_TESTING=0`).
- **Feral** (`103_feral.dsl`): inside Incarnation/Berserk on a pack, no Rake refresh on the target and no Double-Clawed Rake
  spread (the reference Rakes four enemies before its Incarnation, then builds with Swipe and Ravage, `ref-casts.txt`);
  Primal Wrath there only refreshes a Rip the target carries in its pandemic window, or opens a pack none of whose enemies
  within 8 yd has the druid's Rip (wave 3); the "unripped outnumber ripped" clause only outside Incarnation.
- **Arms** (`71_arms.dsl`): on a pack, Execute in its phase before the one-charge Overpower (two charges still first).
- **Restoration** (`264_restoration.dsl`): Chain Lightning after the two Chain Heal rows (two members at 95 percent take
  Chain Heal first).
- `sql/updates/characters/master/2026_12_18_01_characters_bot_rotation_generated.sql` regenerated (`compile_dsl.py
  --migration`, `--verify-migrations` clean); the updater applied it at each boot (`updates` hash 93CD5012... = the file's
  sha1 at f75da1a6c52).

## What blocks the casts (stand +0..+30 s, `*/casts-XX.txt`, `ref-casts.txt`)

- **The GCD.** Every spec casts on cooldown at the stand: Outlaw 0.8 s and Feral 1.0 s (the reference's too), Brewmaster
  ~1.0 s. Arms is the haste-scaled one: 1.0-1.1 s without Bloodlust in the baseline, 0.76-0.85 s with it (wave 2, party
  wd), the reference's 1.14 s before its lust and 0.75 s after. The engine GCD is right (`Spell::TriggerGlobalCooldown`:
  melee abilities scale only through `SPELL_AURA_MOD_GLOBAL_COOLDOWN_BY_HASTE_REGEN`, which Bloodlust's 193 aura feeds via
  `ApplyHasteRegenPercentMod`); the missing haste was the missing lust.
- **Resources.** The reference Feral holds 120/120 Energy through Incarnation and bites at full Energy; ours held 36-60 in the
  baseline because it spent the GCDs on 35-Energy Rakes (Rake 17.8 casts a minute against the reference's 9.1, most of it
  the Double-Clawed spread inside Incarnation). Outlaw and Arms sit at their caps (250 Energy, 1300 Rage) in both: not a
  resource limit. Brewmaster has 67-100 Energy at every Keg Smash: Keg Smash waits for its cooldown (two casts 4 s apart,
  then 9 s), Breath of Fire follows each Keg Smash.
- **Out of range.** Outlaw: 86-95 % of its stand casts within 5 yd in every wave (`*/casts-XX.txt`); the cy build's 66 %
  (its tagger role) does not reproduce on this base. Arms: gaps of 2.0-2.3 s with `not_cast out_of_range` while the pack
  collapses (baseline ua at +1.7 and +11.1 s).
- **Hazard steps / channels.** Restoration: `not_cast hazard_escape` gaps of ~3 s; the other gaps marked `face_hold` are its
  cast times (Chain Heal, Healing Wave, Chain Lightning, Lava Burst), not idle time.
- **A wrong row winning.** Feral Primal Wrath recast on each target change in Incarnation (the target's Rip remaining = 0):
  10.1 casts a minute against 5.45 (fixed in wave 3: 8.3). Restoration: Chain Lightning ahead of Chain Heal (reordered; with
  the whole party above 90 % Chain Lightning still takes the GCD).

## Results, +24 parties, first stand (`summary.md`, `*/census-stand{15,30}.txt`, `*/audit-stand{15,30}.txt`)

Casts per minute at stand +0..+15 / +0..+30 s (9 parties each; reference window 28-61 s):

| spec | ability | reference +30 | base +15 / +30 | w1 +15 / +30 | w2 +15 / +30 | w3 +15 / +30 |
|---|---|---|---|---|---|---|
| Feral | Ferocious Bite | 16.4 | 8.15 / 11.1 | 3.70 / 5.05 | 5.19 / 7.27 | 5.56 / 6.87 |
| Feral | Primal Wrath | 5.45 | 8.52 / 10.3 | 9.63 / 9.90 | 9.63 / 10.1 | 7.04 / 8.28 |
| Feral | Ravage | 7.27 | 4.07 / 4.65 | 4.81 / 8.89 | 5.19 / 9.29 | 6.30 / 11.7 |
| Feral | Swipe | 12.7 | 4.44 / 4.85 | 11.9 / 16.2 | 13.0 / 16.0 | 13.0 / 17.2 |
| Feral | Rake | 9.09 | 15.6 / 17.8 | 4.81 / 2.63 | 5.56 / 3.03 | 5.19 / 2.83 |
| Outlaw | Between the Eyes | 20.0 | 11.9 / 10.1 | 13.7 / 10.5 | 15.9 / 12.1 | 14.4 / 10.9 |
| Outlaw | Blade Flurry | 10.9 | 7.78 / 6.87 | 7.41 / 6.67 | 9.26 / 7.88 | 6.30 / 5.86 |
| Outlaw | Dispatch | 3.64 | 5.19 / 11.7 | 4.44 / 10.9 | 4.44 / 12.3 | 4.81 / 10.5 |
| Arms | Execute | 20.0 | 10.4 / 11.9 | 8.89 / 12.1 | 10.0 / 13.5 | 7.41 / 11.9 |
| Arms | Overpower | 10.9 | 8.52 / 9.29 | 7.78 / 8.08 | 6.30 / 6.87 | 4.81 / 5.66 |
| Arms | Cleave | 18.2 | 11.9 / 13.3 | 11.9 / 13.3 | 12.6 / 14.1 | 13.0 / 13.9 |
| Restoration | Chain Heal | 14.5 | 4.81 / 3.03 | 3.33 / 4.24 | 2.96 / 3.23 | 4.81 / 3.23 |
| Restoration | Healing Wave | 10.9 | 5.19 / 3.43 | 6.67 / 5.05 | 6.67 / 6.46 | 8.89 / 7.68 |
| Restoration | Chain Lightning | 0.00 | 4.44 / 6.46 | 4.81 / 7.47 | 2.96 / 6.26 | 5.19 / 9.09 |
| Brewmaster | Keg Smash | 12.7 | 7.78 / 8.08 | 8.52 / 7.88 | 8.89 / 9.70 | 8.89 / 9.49 |
| Brewmaster | Breath of Fire | 14.5 | 7.04 / 7.68 | 7.41 / 7.47 | 7.41 / 8.89 | 7.78 / 8.89 |

Party damage per in-combat second (sum of the matched specs) against the reference 6.30M (+15) / 6.70M (+30):

| set | +15 | +30 | Brewmaster +30 | Restoration +30 | Feral +30 | Outlaw +30 | Arms +30 |
|---|---|---|---|---|---|---|---|
| base | 0.53 | 0.54 | 0.57 | 0.78 | 0.46 | 0.63 | 0.55 |
| wave 1 | 0.50 | 0.55 | 0.68 | 0.82 | 0.43 | 0.66 | 0.55 |
| wave 2 | 0.52 | 0.61 | 0.60 | 0.96 | 0.52 | 0.75 | 0.58 |
| wave 3 | 0.50 | 0.58 | 0.65 | 1.07 | 0.53 | 0.64 | 0.52 |

The first stand here is the trimmed 9-creature gather (the reference's 17): ours strikes 7.1-8.7 distinct targets a second
against the reference's 11.5-14.0, so the cleave and bleed specs (Feral, Arms) stay further from the reference than the
cast rates alone say.

Kills, survival (`*/stand.txt`), Bloodlust (`*/lust.txt`):

| set | kills by +15 / +30 / +45 (median) | members alive +15 / +30 / +60 (mean) | Bloodlust in the first stand's first 30 s |
|---|---|---|---|
| base | 1 / 2 / 3 | 5.00 / 4.89 / 4.00 | 1 of 10 |
| wave 1 | 0 / 2 / 3 | 4.67 / 4.67 / 3.78 | 1 of 10 |
| wave 2 | 0 / 2 / 3 | 4.78 / 4.67 / 3.44 | 7 of 10 |
| wave 3 | 0 / 2 / 3 | 4.78 / 4.56 / 4.11 | 10 of 10 |

Dispels (`*/dispels.txt`; the first stand carries no Insatiable Hunger on this base, so per landing over 25 min: a landing is
one Insatiable Hunger cast's applications, every dispel of 1238801 in the 30 s after it; consecutive landings 6 s apart share
dispels):

| set | landings | dispels of 1238801 per landing: all / Restoration / Feral | dispels per party in 25 min: Restoration / Feral |
|---|---|---|---|
| reference | 3 in the run | 1-3 in 30 s, Restoration only | 18 / 7 in the whole 27 min run (any aura) |
| base | 198 | 5.26 / 2.70 / 2.56 | 32.0 / 30.0 |
| wave 1 | 188 | 4.14 / 2.75 / 1.39 | 32.0 / 15.3 |
| wave 2 | 162 | 3.67 / 2.62 / 1.04 | 30.4 / 13.1 |
| wave 3 | 189 | 3.95 / 2.76 / 1.19 | 31.8 / 13.8 |

Wipes and route pull at 25 min (`*/capacity25.txt`):

| set | wipes per party (median, mean) | first gather wiped | route pull at 25 min | +2 copy |
|---|---|---|---|---|
| base | 1, 1.22 | 2 of 9 | 12 (9 of 9) | route pull 25; Hoardmonger 444 s, Sentinel 1159 s |
| wave 1 | 2, 1.78 | 3 of 9 | 12 (7), 11 (2) | 26; 470 s, 1018 s |
| wave 2 | 2, 1.67 | 3 of 9 | 12 (6), 11 (3) | 25; 514 s, 1134 s |
| wave 3 | 1, 1.44 | 4 of 9 | 12 (8), 5 (1) | 25; 487 s, 1125 s |

## Read

- Party damage at stand +30 s: 0.54 -> 0.61 / 0.58 of the reference (waves 2, 3, with the first-stand lust); +15 s
  unchanged (0.50-0.53): the lust lands at +3..+6 s and the pack is still closing. Kills by +30 s did not move (median 2 of
  9 in every set), and survival and wipes did not improve (first-gather wipes 2 -> 3-4 of 9, wipes per party 1.22 ->
  1.44-1.78, nine parties a set). The lust spent at the first stand is no longer there for the Spirit of Hunger pack
  (route pull 7) when it is pulled later (Sated 10 min); whether that costs the later pulls is not separated here.
- Feral: Ferocious Bite + Ravage 15.8 -> 18.6 a minute (reference 23.7), Primal Wrath 10.3 -> 8.3 (5.45), Rake 17.8 -> 2.8
  (9.1, all before Incarnation in the reference), Swipe 4.9 -> 17.2 (12.7); damage 0.46 -> 0.53.
- Outlaw: Between the Eyes 10.1 -> 10.9-12.1 (20.0), Blade Flurry 6.9 -> 5.9-7.9 (10.9). The core carries Restless Blades
  (+30 % under Triple Threat/Jackpot), Ace Up Your Sleeve and Gravedigger (`spell_rogue.cpp`); our chains of two
  Between the Eyes in a row show the resets landing, but the reference's runs of 3-7 inside Adrenaline Rush (`ref-casts.txt`
  38.5-42.5 s) are not reached. Not changed here.
- Arms: Execute 11.9 -> 11.9-13.5 (20.0), Overpower 9.3 -> 5.7-6.9 (10.9). The reorder took Overpower casts without adding
  Executes: Execute follows the pack's health (below 35 %) and Sudden Death, and our pack is not in its execute phase in the
  first 30 s as the reference's is (its pack dies at +30..+40 s). The reorder is not supported by these waves; revert or
  keep is the reviewer's call.
- Restoration: Chain Heal 3.0 -> 3.2 (14.5), Healing Wave 3.4 -> 7.7 (10.9), Chain Lightning 6.5 -> 6.3-9.1 (0): our
  party stays above 90 % through the first stand (the reference healer stands at 68 % and heals itself 11 of 22 times),
  so the damage rows take the spare GCDs. Its healing per in-combat second rose 0.78 -> 0.96-1.07 of the reference.
- Brewmaster: Keg Smash 8.1 -> 9.5-9.7 (12.7), Breath of Fire 7.7 -> 8.9 (14.5): the lust's haste on their cooldowns.

## Still open

- The stand-gated rotation rows (`stand_ms`: Restoration's Nature's Swiftness, Astral Shift and Surging Totem at the stand,
  the Feral's and Arms' openers) never fire at a stand of no kind, because `BotPullApproachOrders` sets `StandAtMs` only for
  a kinded stand (BotPullApproachOrders.cpp:748); the trimmed first stand is such a stand. Not edited (the sibling's lane).
- Bloodlust ordered but not cast in 3 wave-2 parties (wa, we, wi: `keystone_lust` at the stand, no `lust_order`; we and wi
  wiped on the first gather, wa did not); wave 3 cast in all ten.
- Outlaw Between the Eyes resets (Ace Up Your Sleeve's chance, Gravedigger's Palmed Bullets) against the reference's chains:
  needs the reference's buff/energize events (`wcl-ref buffs`) and the core's `spells.rogue` debug log.
- Feral Ferocious Bite 6.9 against 16.4: the reference's free bites (Apex Predator's Craving) and its 5-combo-point turnover
  in one GCD (Swipe on 17 targets) are not matched on a 9-creature stand.
- Insatiable Hunger landings repeat every ~6 s on ours (the Effigies live); a non-healer still takes a need after 15 s.

