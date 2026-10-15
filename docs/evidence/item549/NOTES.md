# Item 549: Player::_SaveStoredAuraTeleportLocations

Bug (Player.cpp, _SaveStoredAuraTeleportLocations): CHAR_DEL_CHARACTER_AURA_STORED_LOCATION is
`DELETE ... WHERE Guid = ? AND Spell = ?` but both DELETED and CHANGED paths bound only param 0
(Spell defaulted to 0, delete never matched, the INSERT then hit 1062 on every later save), and the
CHANGED state was never reset to UNCHANGED. Fix: bind param 1 in both deletes, reset State after the INSERT.
Live evidence before the fix: 16 failed INSERTs, `Duplicate entry '99-126892'`. The unfixed binary was not re-run (a second build).

## Acceptance (slice auraloc549, fixed binary, client character Andra guid 4, GM `.aura`/`.unaura 126892`, `saveall` on the console)
Query: `select Guid,Spell,MapId,PositionX,PositionY,PositionZ from character_aura_stored_location where Guid=4`.
Counter: `observe auraloc549 logs --match count --grep 'Duplicate entry'` (the `1062` count of 38 is unrelated
creature DisplayID text such as 141062, the table name appears in no log line).

| step | action | rows for guid 4 | `Duplicate entry` lines |
|---|---|---|---|
| 0 | start | none | 0 |
| 1 | `.aura 126892`, 3x saveall | `4 126892 0 -8949 -132 82.6211` (count = 1) | 0 |
| 2 | `.unaura`, `.go xyz -8900 -200 80 0`, `.aura`, 2x saveall | `4 126892 0 -8900 -200 80` (updated) | 0 |
| 3 | `.unaura`, 2x saveall | none (row deleted) | 0 |

Client driving note: `./client.sh <slice> type <text>` opens the chat box itself; an extra `key Return` before it
leaves the text going to keybinds (opened panels, killed the character).
