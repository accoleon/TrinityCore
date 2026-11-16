# i1021 Melonfruit font (quest 14193/14360)
Source: bots-events.sqlite of slice i1021 (raw DB not archived).
- Fixed data, bot Halsey: `use` cast_result 0 (event 3054, 3074), `objective` 265056 0->1 (3091), `done` step 36, `open` step 37 turnin (3096), `turned_in` (3101).
- Spawn 1021001 deleted (REQUIRES_SPELL_FOCUS = 123), bot Fanley: 3 `use` events (4705, 4713, 4732) cast_result 123, then `problem` item_use_refused (4733), `failed` (4734); after the framework retry 3 more uses (4763-4778) and `parked` stop (4780).
- First refusal on one Melonfruit was 121 (REAGENTS: spell 67402 needs 7 x 48106, SpellReagents row 4445).
