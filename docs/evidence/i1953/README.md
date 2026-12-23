# Turn-in at a gameobject ender's spawn

Three level 8 bots (`turnin.stage`: Ada guid 95, Bel 96, Cyl 97) staged on the guide's turn-in row whose point has no
ender, 144 yd from the gameobject ender's spawn. All three turned the quest in to the gameobject during that row
(step_order 105); no `rewound` row. Event rows: `events.tsv` (id, run_id, t ms, guid, subsystem, feature, type,
payload). The bots' trips carried them within the gameobject search range, so no `turnin_ender_spawn` row was
written: the walk in `UseGameObjectQuestSource` is not exercised by this run.
