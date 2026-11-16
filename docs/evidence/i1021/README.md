# i1021 Melonfruit font (quest 14193/14360)
Source: bots-events.sqlite of slice i1021 (raw DB not archived).
- Fixed data, bot Halsey: `use` cast_result 0 (event 3054, 3074), `objective` 265056 0->1 (3091), `done` step 36, `open` step 37 turnin (3096), `turned_in` (3101).
- Spawn 1021001 deleted (REQUIRES_SPELL_FOCUS = 123), bot Fanley: 3 `use` events (4705, 4713, 4732) cast_result 123, then `problem` item_use_refused (4733), `failed` (4734); after the framework retry 3 more uses (4763-4778) and `parked` stop (4780).
- First refusal on one Melonfruit was 121 (REAGENTS: spell 67402 needs 7 x 48106, SpellReagents row 4445).

## Re-run (item_count column, final build) - bots-events.sqlite of slice i1021
- Import: bot_guide_step item_count read back: Alliance step_order 17 collect 48106 item_count 8 (Horde 23: 8); use rows NULL.
- Organic, bot Yves (guid 17), 0 Melonfruit, staged at 17: `looted` 48106 events 24203, 24217, 24224, 24227, 24269, 24529, 24544 (7), 24829 (8th); step 35 `done` 24830 at 8; no use during collect.
- Step 18 (restaged near the font because the walk hop to the step point z 127 stalls under the platform: `failed hop_failed` 25139): `use` 25163 cast_result 0, `objective` 25165 0->1, `done` 25168, `open` step 37 turnin 25170, `turned_in` 25175. One 48106 use.
- Bound, bot Elrond (1 Melonfruit) at 18: `use` 23893, 23895, 23898 cast_result 121, `problem` item_use_refused 23899, `failed` 23900.

## Run 4 (walk to the font, build de25c6f552) - bots-events.sqlite of slice i1021, extract run4-events.tsv
- Cause: the step point resolves to z 127.05 inside the font's model; a bot opening step 36 more than 30 yd away
  (ROUTED_TRIP_MIN_YD) gets a walk trip whose hop never arrives (OnTargetFloor: 5.8-7.5 yd above the point), so the
  45 s watchdog failed it (Kevyn 23019). A bot opening it within 30 yd plans no trip and DoUse acts (Halsey 1632-1658).
- Fix: UseStepCreatureInReach; the step tick closes the step's walk trip when the row's creature is in the item spell's reach.
- Organic, bot Korban (guid 13, 0 Melonfruit, staged at 17): step 36 `open` 29490 18:27:37 UTC, `trip_open` 29492 (260 yd),
  `trip_close` arrived "use target Cup of Elune Bunny (entry 35381) in the item spell's reach at 2.5 yd" 29694 18:28:34,
  `use` cast_result 0 29695 same tick, `objective` 265056 0->1 29703, `done` 29706, `turned_in` 29712. No hop_failed/item_use_refused.
- Refusal bound on this build, bot Elrond (1 Melonfruit, step 36): `use` cast_result 121 27200/27203/27204, `failed`
  item_use_refused 27206; retry 27222/27224/27225, `failed` 27228 then stop.
- Other zone, Dun Morogh step_order 24 (quest 25792, item 56009, Constriction Totem 41202): `open` 34360, `trip_open` 34362,
  `trip_close` in reach 34370, `use` cast_result 0 34372. No credit: 41202 has no AIName/ScriptName/SmartAI (world data gap).
