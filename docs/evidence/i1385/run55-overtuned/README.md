# Run 55: over-performing mechanics made retail-correct (Affliction, Fury, Restoration shaman)

Retail: Warcraft Logs Nek'zali raid finder, 6 players per hero tree (`scripts/wclhits.py`, `wcl-*.txt`: share, hits/min,
mean hit, crit). Bot: 180 s Raider's Training Dummy windows (`scripts/dummy_mix.py`), stage `dummy.stage`
(`fury.stage` restaged the Fury bots with provisioned gear; the run 51 lines copied first put a shield in the off hand).

## Causes and fixes

| spec | spell | bot before | retail | cause | fix |
|---|---|---|---|---|---|
| Affliction | Dark Harvest 1257065 | 88-99 hits / 180 s (29-33/min), 21-28% (run 52) | 5.5-6.2 hits/min, 3.6% (Hellcaller), 4.5% (Soul Harvester) | the 100 yd area hit every enemy, incl. the dummies the warlock never touched (~11 hits per tick) | `spell_warl_dark_harvest_damage`: only enemies with the warlock's Agony, Corruption, Wither or Unstable Affliction (SimulationCraft `affliction_core_dots_only`) |
| Affliction (Soul Harvester) | Wicked Reaping 449826 | 40 hits / 180 s (13.3/min), 16.9% | 8.2 hits/min, 6.1% | Drain Soul and Malefic Grasp never spent Nightfall 264571 (their Nightfall modifiers reach the channel through duration/period, which never marks the aura as used, so the REQ_SPELLMOD proc never drops it): every channel fired Wicked Reaping | `spell_warl_wicked_reaping_channel` spends one Nightfall stack per channel (SimulationCraft `nightfall->decrement()`); Nightfall's spell_proc adds PROC_ATTR_USE_STACKS_FOR_CHARGES so Shadow Bolt spends one of the two stacks |
| Fury (Slayer) | Slayer's Strike 445579 | 20.2/min, 24% (run 51 pull 1) | 11.5/min, 10.3%; 0.142-0.175 per ability cast, 0.04 per hit | the chance was effect 1 (Arms 25%) and every hit rolled, including triggered strikes (both hands, Rampage's four) | Fury/Protection roll effect 0 (15%), Arms effect 1 (`$?c1[$s2][$s1]`); one roll per ability used (triggered strikes do not roll) |
| Fury | Rampaging Ruin 1299944 | every Rampage (43 hits / 170 s, 3.6-4.0%) | 0.1-0.3% | the script handled the 12.0 layout: effect 5's prevention ran on launch (not on the target), and while Improved Whirlwind was up it cancelled Rampage's four strikes | effect 5 slam only with the talent and the cleave buff; Rampage always strikes four times (SimulationCraft 12.1 Rampage) |
| Fury | Raging Blow / Crushing Blow casts | 97 casts / 180 s (32/min) | 21.3/min | Hack and Slash 383877's proc entry matches all of Rampage's strikes: each rolled the 75% charge refund | `spell_warr_hack_and_slash`: only the first strike 184707 rolls (SimulationCraft `first_attack`) |
| Restoration shaman | damage column (vs_ref 1.80 / 2.44) | Searing Bolt 3606 of Searing Totem 2523: 56.4% / 44.6% of its damage (790 / 612 hits) | Totemic Restoration: no Searing Totem | Lively Totems 445034 effect 0 (dummy aura with trigger 458101, the Enhancement Searing Totem) procced on every cast | `spell_sha_lively_totems_restoration` keeps the trigger off Restoration |

Restoration healing is not over-scaled: run 51 HPS vs_ref 0.74 and 0.65; Condensation 1300642 is 4.2% / 3.0% of the healing.

## Final windows (binary with every fix; `final-window1.txt`, `final-window2.txt`)

| bot | spell | window 1 | window 2 | retail |
|---|---|---|---|---|
| Joelcz, Joeldz (Hellcaller) | Dark Harvest | 4.1% / 3.9% (12 hits each) | 5.0% / 4.6% | 3.6% |
| Joelez, Joelfz (Soul Harvester) | Dark Harvest | 6.5% / 4.8% | 5.3% / 6.4% | 4.5% |
| Joelez, Joelfz | Wicked Reaping | 9.0% / 8.7% (15-16 hits, 5.0-5.3/min) | 10.7% / 8.2% (16-17 hits) | 6.1%, 8.2/min |
| Hrwarrcz, Hrwarrdz (Fury) | Slayer's Strike | 11.7% / 4.5% (26 / 12 hits; 0.16 / 0.08 per cast) | 9.8% / 10.0% (25 / 29; 0.15 / 0.18 per cast) | 10.3%, 0.14-0.18 per cast |
| Hrwarrcz, Hrwarrdz | Raging Blow + Crushing Blow casts | 77 / 76 | 84 / 80 | 64 per 180 s |
| Agdemcz (Restoration) | damage: Lightning Bolt / Lava Burst / Flame Shock, Searing Bolt | 45.6 / 46.0 / 8.4%, none | 48.1 / 43.1 / 8.9%, none | 44.0 / 38.1 / 6.2%, none |

Wicked Reaping's hit rate is below retail; its share is above retail because the dummy windows lack retail's Malefic Grasp-heavy
build and target count. Fury's shares are still not retail's: Crushing Blow + Raging Blow are 41-49% against 21% because the
bots cast no Execute (5308, 6.9% retail), no Bladestorm (46924, 7.9%) and Rampage 15/min against 27/min (rage); those are
missing casts, not over-hits.

## Test-site notes
- The rotation's strike_hazard gate refused Dark Harvest 1257052 and Darkglare 205180 (37 times) while a Raider's Training
  Dummy within 100 yd was out of combat; Joeldz and Joelfz fight 850242 and 850240 so every dummy is in combat.
- Fury on 850244 cast Whirlwind (another dummy within its 10 yd): `dummy-fury-850244-two-targets.txt`; Fury moved to 850249.
