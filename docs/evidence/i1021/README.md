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
