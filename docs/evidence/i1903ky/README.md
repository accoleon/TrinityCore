# Den of Nalorakk: the keystone route of the Blood Death Knight party

Reference: raider.io run 26968381 (+24), Warcraft Logs nMqTCFLx9XH31vG6#14, 1822 s, no death.

## The reference on our spawns
`reference-pulls.md` (`readers/ref_pulls.py`): each creature, its spawn, first hit, death, and the 35 pulls with overlaps, tank stand and
forces. Every creature but one has a spawn; together they give 730 of 729 forces. Not matched: a Curious Yearling (0 forces) first hit at
727.1 s at (4416,-5521). One Thornclaw Gatherer patrols in the logs; ours (11000594) stood still (world migrations 65 and 66).

## How a party gets a route
The guide holds several keystone routes: `named_route ID NAME tank SPECIALIZATION`, with `route keystone/NAME`, `pull N of NAME` and `lust route
NAME/N` lines (`guides/`, `compile_dungeon_guide.named_route.patch.txt`, which goes on top of i1903ea's `tank_at` patch). Table `bot_dungeon_route`, column `route`
on the route pull, pull chain and lust tables. A party follows, in this order: the route it was given (`keystone_route NAME` in a stage file's party
block, `.bots dungeon route <character> <name|default|auto>`), the route of its tank's specialization, the guide's own route.

## Waves (carry switched off in both, as in the earlier party runs)
| | build | parties |
|---|---|---|
| wave 1 | 821779d9bc4 | Blood group: four +20 and four +24 on the new route, four +24 on the old one; ended early, 1040-1250 s after the keys |
| wave 2 | 0849accb432 | earlier (Brewmaster) group: four +20 and four +24 on the new route, four +24 on the old one; two +20 Blood parties, route chosen by the tank |

`wave-N/table.txt` (`readers/table.py`), `wave-N/pulls.txt` (`readers/pulls.py`), `wave-2/off-route-whole-key.txt` (`readers/after_boss.py`),
`readers/wave.sh` (driver), `readers/why.py` (a party's pull decisions between two seconds). A party's table window ends at its third wipe.

## Not run
The last commit (hold spot at a far pack, wider search box, no overlap past a pull a patrol closes, migration 66) was built and booted and passed the offline tests;
no party has run on it.
