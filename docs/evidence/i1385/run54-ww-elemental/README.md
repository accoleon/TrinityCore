# Run 54: Windwalker (Conduit of the Celestials) and Elemental damage gaps (slice slice-i1385-r54)

`bots.conf`: `Bot.Raid.Enabled = 1`, `Bot.Raid.DungeonId = "3316"`, `Bot.Debug.SpellHits = 1`, `Bot.Debug.CombatMetrics = 1`.
Dummy stage `dummy.stage` (run 51 `Andersvb` / `Argyllvb` gear and default builds: two Windwalkers on 850244, one by 850245 with
two more dummies, two Elementals on 850249). Raid stage `wing1-qa.stage` (run 51 `wing1-vb` under suffix `qa`, fresh roster).
Warcraft Logs Elemental shares: `wcl-elemental-breakdown.txt` (run 52's `wclbreak.py`, 6 Farseer players); Windwalker Conduit
shares: run 52 `wcl-breakdown.txt` (hero subtree 64).

## Causes and fixes

| defect | cause | fix |
|---|---|---|
| Whirling Dragon Punch 152175 never cast | Rising Sun Kick 107428 recovers through the one-charge category 1518 (DB2 SpellCategory MaxCharges 1, 10 s), not a spell cooldown, so `GetRemainingCooldown(rsk)` was 0 and the enabler 196742 was never applied; Rushing Wind Kick 467307 shares the category but carried no enabler | `spell_monk_whirling_dragon_punch_enabler` reads the charge recovery and is registered on 467307 |
| Whirling Dragon Punch, once cast, dealt nothing | 152175 is an aura (periodic dummy 250 ms + knock back); nothing cast 451767 / 158221 | `spell_monk_whirling_dragon_punch` (451767 on the target) and its aura (158221 on ticks 1-3, SimulationCraft's 0/1/2), `spell_monk_whirling_dragon_punch_area` (reduced beyond 5 targets) |
| Rising Sun Kick resets (Zenith, Combo Breaker's Rushing Wind Kick) | `ResetCooldown(107428)` does not restore the category charge | `ResetRisingSunKick`: resets the cooldown and the charges, ends the enabler |
| Touch of Death 322109 refused `SPELL_FAILED_TARGET_AURASTATE` ~36 per 180 s | SpellAuraRestrictions TargetAuraSpell 1221044 (Touch of Death Notification), which nothing applied; 322109 EFFECT_0 has 0 base points and no script | `spell_monk_improved_touch_of_death` (322113 ticks 500 ms, marks the current target with 1221044 when its health is under the monk's maximum health or at 15%); `spell_monk_touch_of_death` (a creature under the monk's maximum health takes its health, else EFFECT_2 35% of the monk's maximum health); rotation rule gated on the same health state |
| Strength of the Black Ox 443110 (Windwalker part) | only the Mistweaver Enveloping Mist part existed | Blackout Kick spends 443112: 443110 EFFECT_2 (2) Teachings of the Monastery stacks refunded, Niuzao's stomp 443127 on the target (reduced beyond EFFECT_1 = 5 targets) |
| Zenith Stomp 1272696 never landed | the talent 1272694 is not passive (`HasAura` false) and 1272696 needs the caster aura 1291484 ("Zenith Stomp may be cast"), which nothing applies (`cast result 26` = `SPELL_FAILED_CASTER_AURASTATE`) | known-talent check and `TRIGGERED_IGNORE_CASTER_AURASTATE`; `cast result 0`, 82,797 on the dummy (zenith-check boot, after the windows and the pull) |
| Xuen 63508 dealt no spell damage | no script drives Crackling Tiger Lightning 123999 / 123996; the effigy's own attack power made it ~9 per hit | `spell_monk_invoke_xuen` applies 123999 to the summoned Xuen, `spell_monk_crackling_tiger_lightning` uses the monk's attack power (~1.2k per hit, 3 targets) |
| Elemental Blast about 11-12 casts a minute (retail 5.3) | Inundate 378776's DB2 proc (ProcTypeMask 0x11000, no spell class mask) gave 378777 (8 Maelstrom) on every spell: 423 of the bot's energizes, 3114 of 5130 Maelstrom in 365 s (`maelstrom-ledger-before-Argyllra.txt`); SimulationCraft grants it on Purge, Cleanse Spirit, Healing Stream Totem, Hex and Wind Shear only | `spell_sha_inundate` CheckProc: those casts (Hex by its polymorph mechanic) in combat. After: 0 Inundate energizes, 2344 Maelstrom in, 2340 spent (`maelstrom-ledger-after-Argyllra.txt`) |
| Earthquake 10.9% (run 38) / 2.3% (run 51) vs retail 0.1%; Chain Lightning | the rotation cast Earthquake and Chain Lightning from 2 targets | SimulationCraft's midnight list: Chain Lightning from 3 targets, Earthquake over Elemental Blast from 5 |

Maelstrom generation after the fix matches SimulationCraft's spec data (343725): Lightning Bolt 214815 6, Lightning Bolt Overload
214816 2, Lava Burst 8, Lava Burst Overload 3, Flame Shock 3. Lava Burst: 45-48 casts per 180 s before and after (charges, Lava
Surge and Flame Shock unchanged); the Lava Surge script procs more often than SimulationCraft's curve (expected 7 ticks per proc at
its 10% against 10), so it is not the cause of the lower share. The spell hit metrics now record `energize` / `spend` events
(`Combat/metrics`) while `Bot.Debug.SpellHits` is on.

## Dummy windows (180 s from the first dummy hit, `scripts/dummy_window.py`, summons included)

| bot | before w1 | before w2 | mid w1 | mid w2 | after w1 | after w2 |
|---|---|---|---|---|---|---|
| Andersra (WW, 850244) | 61929 | 66664 | 73636 | 69470 | 70633 | 59274 |
| Andersrb (WW, 850244) | 59364 | 55648 | 65565 | 63419 | 63335 | 69892 |
| Andersrc (WW, three dummies) | 74381 | 62740 | 115570 | 128162 | 116505 | 111766 |
| Argyllra (Elemental) | 110362 | 124450 | 118300 | 107873 | 95845 | 97328 |
| Argyllrb (Elemental) | 118306 | 112964 | 104609 | 102698 | 90271 | 103015 |

Before: 8f03eaca82. Mid (`dummy-ww-mid-window*.txt`): 2bb27167bd + the Touch of Death rotation gate (enabler, Touch of Death,
Black Ox; Whirling Dragon Punch cast 7-8 times with no damage; Elemental unchanged, Inundate still on). After: 35d370738d (all
fixes except Zenith Stomp's caster aura). Touch of Death refusals: 35-36 per window before, 0 after. Elemental Blast casts 34-37
before, 19-21 after; Elemental damage falls because the extra Maelstrom was the Inundate defect.

## Raid finder pull (encounter 1, `pull-encounter-1.txt|json`, binary 35d370738d)

Kill 265.5 s (run 51 pull 2: 246.0 s), no deaths, no wipe. Windwalker Andersqa vs_ref 0.49 (run 51 pull 2: 0.49);
Elemental Argyllqa vs_ref 0.33 (0.58). Argyllqa was active 41.8% (run 51: 72.0%) and took 8.41 M from Latent Cultist 1288554 in
104 ticks, Joelqa 9.11 M in 105 (no other bot over 0.6 M): both stood in the cultist's necrotic area (`casting-loss-encounter-1.txt`:
28.0 and 26.7 casts a minute). Per-spell shares of the pull: `pull-spells-encounter-1.txt` (`scripts/pull_spells.py`) and
`pull-shares-*.txt` (the report's top 10 beside Warcraft Logs).

| Windwalker spell | bot % | retail % (Conduit) |
|---|---|---|
| Fists of Fury 117418 + 113656 | 23.0 | 31.0 |
| Rising Sun Kick 185099 | 12.7 | 16.6 |
| Dual Threat 451839 | 10.3 | 5.9 |
| Spinning Crane Kick 107270 | 10.1 | 12.6 |
| Blackout Kick 100784 + 228649 | 13.0 | 3.8 |
| Tiger Palm 100780 | 6.6 | 2.1 |
| Touch of Death 322109 | 5.4 | 2.4 |
| Whirling Dragon Punch 158221 + 451767 | 5.5 | 3.9 |
| Rushing Wind Kick 468179 | 3.8 | 5.2 |
| Celestial Conduit 443038 | 3.5 | 1.0 |
| Strength of the Black Ox 443127 | 1.7 | 0.4 |
| Xuen 123996 | 0.5 | 2.8 (Xuen, all) |

| Elemental spell | bot % | retail % (Farseer) |
|---|---|---|
| Elemental Blast 117014 | 23.4 | 32.7 |
| Lightning Bolt 188196 + 45284 | 27.4 | 17.0 |
| Lava Burst 285452 + 285466 | 14.9 | 17.6 |
| Call of the Ancestors (221177) | 10.2 | 15.4 |
| Flame Shock 188389 | 9.8 | 4.6 |
| Primal Fire Elemental (61029) | 6.2 | 5.4 |
| Primal Storm Elemental (77942) | 3.6 | 4.6 |
| Earthquake 77478 | 0 | 0.1 |

Left: Elemental Blast deals 3.3x a Lightning Bolt per cast on the bot (237k vs 75k) where the retail shares need about 7x
(`.bots dmgmods Argyllra 117014` lists Tectonic Collapse +20%, the 12.1 2pc +25%); Blackout Kick and Tiger Palm are 3x their retail
shares with Fists of Fury and Rising Sun Kick short.
