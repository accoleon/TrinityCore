# Stranded bots and flights released in the air (item 2041)

`stranded.stage`, one wave, staged 04:08:06 UTC and read until 04:12:30. `key-events.txt` holds the events.

| bot | result |
|---|---|
| Afagdem | off the navmesh at its place, flights refused: `island_recovery_start` 04:10:47 (`stranded`), graveyard 04:10:48, next leg launched 04:10:48, hunts on |
| Afkeel | stall trip kept, flown 15 yd to the object 04:09:14, step done 04:09:16; no recovery |
| Afkaisa | stranded trip 04:10:45; with the hunt off, the target layer's chase took it out of the pocket at 04:11:13; no recovery |
| Aflumen | flew off the platform at 04:09:43, not stranded there; blocked 90 s under one creature later without a recovery |
| Afaira, Afairb | hunt and land at their stands; no choice changed in the air |
| Afcontr | no recovery; it moved on through its guide, so a long wait for a respawn was not seen |

No leg was `cancelled` by a hunt or a step change on this build: each was `released` and `replaced` in the air. Every hunt landing was at its stand.

Not exercised: the Hearthstone branch, a recovery from a closed navmesh island, a released leg whose replacement is refused.

## Wave on the rebased tip (`stranded-tip.stage`)

- Ahagdem: `island_recovery_start` (stranded) at (973.4, 159.4, 165.1), graveyard teleport, as in the first wave.
- Ahairb: a creature chosen in the air was refused a leg (`leg_refused_in_air`); the bot flew on and chose another one.
- No recovery started for a bot that was not stranded.
- Not exercised: the Hearthstone branch (older code), a recovery from a closed navmesh island, one started by a step's own walk.
