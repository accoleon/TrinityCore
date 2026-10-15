# Item 549: Player::_SaveStoredAuraTeleportLocations

Bug (Player.cpp, _SaveStoredAuraTeleportLocations): CHAR_DEL_CHARACTER_AURA_STORED_LOCATION is
`DELETE ... WHERE Guid = ? AND Spell = ?` but both DELETED and CHANGED paths bound only param 0
(Spell defaulted to 0, delete never matched, the INSERT then hit 1062 on every later save), and the
CHANGED state was never reset to UNCHANGED. Fix: bind param 1 in both deletes, reset State after the INSERT.
Live evidence before the fix: 16 failed INSERTs, `Duplicate entry '99-126892'`. The unfixed binary was not re-run (a second build).

## Acceptance (slice auraloc549, fixed binary 9e89fce693 tree, real Monk)
The first run forced `.aura 126892` onto a paladin (Andra, guid 4) and was superseded (confounded: monk-only spell on a non-monk).

Character: **Nolen, guid 12, Human (race 1) Monk (class 10), level 27**, a bot-created monk moved to client account 1#1
with console `character changeaccount Nolen 1#1` (no DB write). Zen Pilgrimage (126892) is in
SkillLineAbility 27161 (SkillLine 829, AcquireMethod 2, SpellLevels 11); there is no trainer_spell or spell_learn_spell row.
Path: **the client reported "You already know that spell" when `.learn 126892` was typed, so it was already known
natively at level 27** (character_spell did not list it; it is a skill-line auto-learn). `.learn` taught nothing.
Every cast was typed in client chat as `/cast Zen Pilgrimage`; no `.aura`/`.unaura`/`.cast`. The same `/cast Zen Pilgrimage`
while at the Peak is the Return button (126895): it sent the monk back. Typing `/cast Zen Pilgrimage: Return` and key `2` did nothing.
GM `.go xyz`/console `tele name`/`revive` were used only to move the monk. Query:
`select Guid,Spell,MapId,PositionX,PositionY,PositionZ from character_aura_stored_location where Guid=12`.
Counters: `observe auraloc549 logs --match count --grep 'Duplicate entry'` and `--grep aura_stored_location`, both 0 at every step.

Baseline quirk: guid 12 already had a stale row `12 126892 0 -10316.9 357.09 59.8509` (no matching character_aura) from an
earlier bot run; the first cast overwrote it with A (same key), with no error.

| step | action | result | Duplicate / aura_stored_location lines |
|---|---|---|---|
| 1 | A = Stormwind map 0 (-8308.7, 336.391, 110.298); `/cast Zen Pilgrimage`; character lands map 870 (3826.87, 1795.74, 950.35), aura 126892 in character_aura; 3x saveall | 1 row: `12 126892 0 -8308.7 336.391 110.298` | 0 / 0 |
| 2 | `/cast Zen Pilgrimage` again (is Return); back at map 0 (-8308.7, 336.391, 110.298); saveall | aura gone, 0 rows | 0 / 0 |
| 3 | B = Shadowglen map 1 (10334, 833.902, 1326.11) (first attempts at Valley of Trials failed: Orc guards killed the Alliance monk); cast; map 870; 2x saveall | 1 row: `12 126892 1 10334 833.902 1326.11`, aura present | 0 / 0 |
| 4 | at the Peak, recast | the same spell button is Return (126895), so no overwrite of the stored point is offered by the client; not testable, skipped | |
| 5 | `/logout` with the aura active (row and aura persisted in DB), reselect Nolen, enter world (map 870), 2x saveall | still 1 row `12 126892 1 10334 833.902 1326.11`, aura present | 0 / 0 |
| 6 (extra) | after the relog, `/cast Zen Pilgrimage` (Return) | monk back at map 1 (10334, 833.902); saveall: row gone | 0 / 0 |

Client driving notes: `./client.sh <slice> type <text>` opens the chat box itself; an extra `key Return` before it
sends text to keybinds. While dead or in the ghost state, typed chat did not take; use console `revive`/`tele name`.
