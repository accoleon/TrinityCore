# i1712bp: Shadow Priest against the reference player of vNkXcCVTYx2p8BZD#1 (The Twin Fangs, raid finder)

Staging: `stacks/active/_stage/i1712bp-3x.stage` (a copy of `docs/evidence/i1712bl/i1712bl-3x.stage`: three
concurrent copies of `docs/reference/wcl/3421-raid-finder-twin-fangs.stage`), fresh bots each wave (`.bots delete` of
all 75 after the restart, every bot `created`). Gap tables: `gap.py` (median of the 3 pulls per side; our ids that
Warcraft Logs reports under another id summed under it: 147193 = 413231 + 1264176 + 1264177, 120644 = 390964,
373277 = 373279, 373280 = 1243105 + 1243106). Retail casts per minute: `reference-priest-casts.txt`.

| wave | build | pulls | Bot.Debug.SpellHits |
|---|---|---|---|
| before | ef741ff63b (bots tip, i1712bl landed) | 1-3 | 0 |
| before (diagnostic) | ef741ff63b | 4-6 | 1 |
| after-1 | a25c64d528 | 7-9 | 1 |
| after-2 (Screams period collapse, superseded) | 126f8d4791 | 10-12 | 1 |
| after-2b (debug log build) | 126f8d4791 + log | 13-15 | 1 |
| after-3 | 6c195b329d | 16-18 | 1 |
| after-4 | c8ad628373 | 19-21 | 1 |
| after-5 (final) | a9b4c30484 | 22-24 | 1 |

## Causes

- Hallucinations (280752, a Shadow specialization spell, SpecializationSpells row 6789) procs on PROC_FLAG_2_CAST_SUCCESSFUL
  with no class mask in the client data: every successful cast fired 199579 (6 Insanity, 1 s cooldown). Pull 4:
  `energize 199579 x716, 429600 raw, 294280 gained` against 69 Insanity from every other source together
  (`energize`/`periodic_energize` events, Bot.Debug.SpellHits). That paid for 79-82 Shadow Word: Madness per pull
  (28 per minute against retail 9.0) and left Mind Flay no global cooldown (0 casts). spell_proc row: family masks of
  Dispel Magic, Mass Dispel, Purify Disease, Power Word: Shield.
- Shadowy Apparitions came only from Shadow Word: Madness. SimulationCraft midnight `trigger_shadowy_apparitions`
  call sites: Shadow Word: Madness impact, Shadow Word: Pain impact and ticks (Tormented Spirits 391284, 13 percent
  divided by afflicted targets^0.9, doubled on a critical strike), Mind Flay: Insanity cast (Energy Cycle 453828,
  effect 1 = 100 percent), Idol effects (Void Apparitions 1264096). None of Tormented Spirits, Energy Cycle, Void
  Apparitions (1264096/1264104/1264107), Maddening Tentacles (1279353), Idol of N'Zoth (373280) or Screams of the
  Void (375767) had a script.
- Idol of N'Zoth: per-cast Horrific Visions counts from SimulationCraft (Madness 12, Void Volley 10, Voidform 10,
  Mind Blast 6, Vampiric Touch 4, Shadow Word: Death 4, Shadow Word: Pain 3; Mind Flay ticks 1, Void Torrent ticks 2);
  1243069 stacks to 99, so the 100 threshold resets with the overflow. Retail 11 Horrific Visions and 9 Visions of
  N'Zoth; ours 13 and 10 in after-3.
- Shadeburst (1231479) fired from every apparition missile (148859 effect 2), on every Vampiric Touch target and from
  Idol-conjured apparitions; SimulationCraft fires it only for the apparition reaching the primary target and never
  for Idol-conjured ones.
- Screams of the Void: the talent's label modifiers (219, label 2327) already set the buff's effect 0 to -28.6 (-44 with
  Incessant Screams); passing the values again pushed the period modifier past -100 percent in after-2 (Vampiric Touch
  ticks every 170 ms: 406 of 450 ticks under 400 ms on Vexhul, pull 10). After the fix the period toggles 1490 -> 834
  ms and back (debug lines, pull 13-15 build).
- Idol of Yogg-Saron stacked once per Vampiric Touch target an apparition reached; retail: 125 stack applications =
  125 apparition conjurings, 8 Things from Beyond (20 stacks each plus Tentacle Slam draws). Ours after-3: 269-364
  stacks and 15 summons per pull.
- The Thing from Beyond cast Void Spike (2 s) with no haste: 57-64 casts for 8-9 summons against retail 93 for 7; with
  its priest's spell haste 74-80 (after-5). Per hit 5.1k against retail 6.06k is left.
- Shadow Word: Madness's aura script bound EFFECT_1 as SPELL_AURA_PERIODIC_LEECH (`did not match dbc effect data` at
  boot); bound to EFFECT_2, which now also carries the Maddening Tentacles percent.

## Result (gap-before-after5.txt; before 1-3 against after-5 22-24, median per pull)

Shadow 158.1 / 150.6 / 156.8 k/s (0.85 / 0.81 / 0.85 of 185.1) -> 176.2 / 172.7 / 176.0 (0.95 / 0.93 / 0.95). Shadow Word:
Madness 26.2 -> 10.3 casts per minute (retail 9.0), Mind Flay 0 -> 6.0 (retail 10.5), Shadowy Apparition 9.3 -> 22.1
k/s (23.2), Shadeburst 19.9 -> 11.4 (14.6), Idol of N'Zoth 0 -> 4.3 (4.1), Vampiric Touch 7.4 -> 10.9 (14.8). Raid
damage 0.85-0.96 -> 0.95-0.97 of 3418.1 k/s; kill 167.8-188.0 s -> 165.5-168.9 s (reference 160.2, band to 200.3); no
deaths in any pull.

## Left

- Idol of C'Thun (377349, 1.9 k/s): needs the Void Tendril / Void Lasher creature and its AI; the Tentacle Slam draw
  for C'Thun and Y'Shaarj only conjures the Void Apparitions.
- Shadow Word: Death 9.7 k/s, ~280-390k per hit against retail 2.7 k/s and ~110k per cast: the +150 percent below 20
  percent health and the spec aura's +254 percent (137033 effect 14) match SimulationCraft and the client data; the
  reference's 4 casts start at 108.5 s, the difference is not explained by a read here.
- Haunting Shadows (1279355) Shadow Word: Pain / Vampiric Touch extension is not scripted (its +10 percent damage is a
  client-data modifier and applies).
- Auspicious Spirits gives 1 Insanity per apparition hit; SimulationCraft rolls a chance scaled by apparitions spawned.
