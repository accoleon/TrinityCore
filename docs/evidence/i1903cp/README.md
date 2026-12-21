# i1903cp: damage dealers' first 15 s at the first stand, against the reference (item 1903)

Base: `slice/i1903co` (Roll spacing, Wind Rush Totem, Elixir of Determination; not on bots yet), linear. Staging:
`den-key24.stage` / `den-key2.stage` (i1903co's, as is), fresh suffixes, 9 +24 parties and one +2 copy per wave, no GM
command. Reference: mplus-ref 26582959 (Warcraft Logs Rq8vjW6TXLaMwYPA#1, +24). Every table is
`tools/mplus-compare/mplus-compare <cmd> --ref 26582959 --window gather:1 --after 15` (the stand -3 s to +15 s), `kills.py`
(creatures the party kills from the first stand row to +15 / +30 s) and i1903co's `route.py`.

| set | run_id | build | +24 parties | minutes |
|---|---|---|---|---|
| `before/` | i1903co run 8 | i1903co tip | qa-qi, ra-ri | 21 |
| `mid/` | 4 | + stand boon latched during the gather, Primal Wrath Rip duration | ta-ti, ua-ui | 22 |
| `after/` | 5 | + one stand use per stand | va-vi, wa-wi | 23 |
| `after-x/` | 6 | + the hazard escape finishes the boon cast (first stand only) | xa-xi | 8 |

## Cause found: the Feral burned Warding Incense under the stacked pack

The stand boon (`BotBoonOrders`, Warding Incense 257419 / Burn Incense 1271538, a Druid in Bear Form) was latched at the
stand's collapse (`StandAtMs`), so the Feral walked 28 yd off the stack, took Bear Form and cast 4 s while the pack
arrived; Rotten Ground moves broke the cast (first use `missed no_outcome` in 9 of 14 i1903co parties), the retry took Bear
Form again, and the Feral's burst came at +11..+17 s. The reference Feral burns it at 27-31 s, inside the gather (16.3-31 s),
and opens the stand in Cat Form. Now the stand boon latches once the members' wait point is within 35 yd of the party stand:
the use fires 9-20 s before the stand (`mid/`, `after/`: 24 of 33 +24 parties with an order landed it before the stand, 7 never did); a stand gets one use; the
hazard escape finishes the boon's cast (`after-x/`: 8 of 8 +24 parties landed, 2 `finish_cast why=boon_use`).

## Primal Wrath's Rip lasted 19.2 s, Tear 0.93 of a Rip hit

`Rip and Tear` debug (slice `Logger.spells.druid=2`): a 5-point Primal Wrath's Rip read `x 17 ticks`; the reference's
un-refreshed Primal Wrath Rip ticks 9 times over 9.6 s (Tear 4 ticks over 6.4 s; non-crit tick median Rip 22.5k, Tear
10.7k, 0.47). Cause: the triggered Rip's own power cost reads one combo point, so its duration is 8 s before the
`SPELLVALUE_DURATION_PCT` scale computed against Rip's 4 s base (x3 = 19.2 s after Circle of Life and Death). The scale now
reads `CalcSpellDuration` with the Rip's own cost: `x 11 ticks` after (hasted, 9.6 s), Tear per hit 0.44 of Rip's (ours, no
crit flag: Rip 52.0k, Tear 22.9k) against the reference's 0.53 (49.7k / 26.3k with crits).

## First 15 s at the stand (pooled +24 parties)

| | reference | before | mid | after | after-x |
|---|---|---|---|---|---|
| party damage /in-combat s, of the reference | 6.30M | 0.44 | 0.60 | 0.59 | 0.55 |
| Feral | 2.49M | 0.12 | 0.50 | 0.55 | 0.51 |
| Arms | 1.48M | 0.75 | 0.78 | 0.66 | 0.63 |
| Outlaw | 1.51M | 0.52 | 0.53 | 0.52 | 0.48 |
| Brewmaster | 738k | 0.69 | 0.66 | 0.67 | 0.57 |
| Feral Tiger's Fury / Incarnation, first after the stand | +5.0 / +5.0 s | +12.3 / +12.2 | +6.0 / +5.9 | +5.8 / +5.7 | +7.5 / +7.4 |
| Feral Primal Wrath / Frantic Frenzy, first | +5.4 / +6.4 s | +12.9 / +17.0 | +8.5 / +6.9 | +6.9 / +9.1 | +8.7 / +8.4 |
| Feral Swipe cpm | 3.76 | 5.06 | 9.59 | 12.4 | - |
| Feral Primal Wrath cpm | 7.52 | 2.08 | 8.50 | 8.26 | - |
| Feral Rake cpm | 18.8 | 1.79 | 6.58 | 6.96 | - |
| Feral Ferocious Bite cpm | 11.3 | 0.30 | 6.31 | 6.96 | - |
| Arms Mortal Strike cpm (hand casts) | 14.2 | 2.48 | 3.54 | 1.81 | - |
| Arms Execute 281000 cpm | 14.2 | 8.94 | 8.53 | 9.50 | - |
| Outlaw Between the Eyes cpm | 25.4 | 8.69 | 9.75 | 9.63 | - |
| creatures killed by stand +15 / +30 s (median, of 17) | 17 by ~+60 | 0 / 2 | 0 / 3 | 0.5 / 4 | 0.5 / 4.5 |
| +2 copies killed by +15 / +30 s | - | 6, 8 / 18, 18 | 15, 18 / 18, 19 | 16, 5 / 17, 18 | 18 / 20 |

## Stand survival and route (route.py, +24 parties)

| | before (i1903co after) | mid | after |
|---|---|---|---|
| members alive at stand +15 / +30 / +60 s, mean | 4.29 / 2.93 / 0.36 | 4.26 / 3.16 / 0.53 | 4.44 / 3.11 / 0.67 |
| tank alive at stand +15 / +30 / +60 s | 13/14, 11/14, 1/14 | 18/19, 16/19, 2/19 | 17/18, 15/18, 3/18 |
| route pull 10 reached (at the snapshot) | 16/18 (21 min) | 17/18 (22 min) | 11/18 (23 min) |
| first wipe at route pull 1 | 18/18 | 18/18 | 18/18 |

`after/` route pull 10: va (no stand), vc, vh at pull 1 after two wipes, ve, vf, we at 5 at the 23 min snapshot; vc and vh
are two of the four whose stand use the Rotten Ground cancel broke (after-x's fix); vh was still clearing pull 1's
leftovers (`pull_n 2` walk_plan rows) after its regroup. Not read further.

## Reads that are not a bot defect, and what is still open

- **Arms Mortal Strike cpm is a census artifact**: the reference's Mortal Strikes at the stand come 0.6-1.0 s apart inside
  each Bladestorm (37.0, 37.9, 38.9, 39.8 s; 47.1-49.7 s): Unhinged 386628's automatic casts, which Warcraft Logs records
  as casts. Ours casts them too (`spell_warr_bladestorm_strike_unhinged`; 5.5 Mortal Strike volleys per Bladestorm) but
  the census counts only rotation casts. Ours Mortal Strike damage share 6.73% against 1.66%: not below the reference.
- **Arms Execute 9.5 against 14.2 cpm**: the reference Executes, Mortal Strikes and Overpowers one target (Spirit of
  Hunger 245855, 40.8M health) while Cleave hits the pack; ours fights the tank's target. Open.
- **Outlaw Between the Eyes 9.6 against 25.4 cpm**: the reference casts it 0.8 s apart (38.5-42.5 s) against its 45 s
  cooldown; no reference aura explains it (Crackshot 424254's -100% cooldown needs Stealth, 6% uptime; Gravedigger
  1265935 1.4/min). Needs a retail mechanic read (SimulationCraft `sc_rogue.cpp`). Open.
- **Feral Rake opener**: the reference opens the stand with four Double-Clawed Rakes (32.4-35.4 s) before Incarnation;
  ours Swipes first (Swipe 12.4 against 3.76 cpm). SimulationCraft's aoe_builder puts `rake,target_if=refreshable` above
  Swipe; `103_feral.dsl` skips the spread Rake on Clearcasting and in Incarnation. Not changed in this run.
- **Rip's tick amount**: `spell_dru_rip::CalculateAmount` still adds combo points percent of attack power per tick (the
  WotLK formula). Not changed.
- The first stand still wipes 18/18: 0-0.5 creatures dead by +15 s; party damage 0.59 of the reference.

## Files

- `before/`, `mid/`, `after/`, `after-x/`: `audit-`, `census-`, `gather-gather1-15s.txt`, `kills.txt`, `route.txt`;
  `after/report/` = `mplus-compare all --out` (default windows).
- `kills.py`: creatures killed from the first stand per party.
- `RAW-WINDOWS.md`: the telemetry archive.
