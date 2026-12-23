# Lantern forging at the Isle of Dorn forge

- `forge.stage`: two level 77 bots on the guide's talk step (staged with `--suffix D` for the passing run).
- `forge.check`: `observe <slice> check --since-boot` over the passing boot.
- `pass-events.tsv`: guide events of the two bots, from step open to the next quest's accept.

Runs before the passing one, each with fresh bots:

| boot | result | cause |
|---|---|---|
| 1 | both bots stay on the first material row | the bound click row casts the lock key spell again at a used goober |
| 2 | both bots loop over the two rows | the script's credit names no source object, refused for the quest's `NO_CREDIT_FOR_PROXY` flag |
| 3 | both bots loop over the two rows | a goober with `noDamageImmune` 0 and `consumable` 0 has no respawn delay, so the per-player used state ends on the next update |
| 4 | both bots turn the quest in | |

Not exercised: the ore-first order, a use before the talk, the state's expiry after the respawn time, a client's click,
Korgran's lines on screen.
