# Turn-in and accept at a gameobject's spawn away from the guide point

Final run: three level 8 bots (`turnin.stage`: Dana guid 98, Edda 99, Fenna 100) staged on the guide's turn-in row whose
point is 144 yd from the only gameobject that ends the quest and starts the next one. All three turned the quest in and
accepted the next quest at the gameobject during step_order 105, about 20 s after opening it, with no `rewound` row, and
went on to step_order 112. Event rows: `events.tsv` (id, run_id, t ms, guid, subsystem, feature, type, payload).

An earlier run with only the turn-in part of the change turned the quest in, then walked back to the guide point for the
accept row.

The trips carry the bots to the spawn, so the fallback walk in `UseGameObjectQuestSource` is not exercised.
