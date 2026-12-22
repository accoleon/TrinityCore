# Externals one member casts on another

Den of Nalorakk at +24. No party was staged: the effect in a run is **not measured**. Tables: `tables/`, readers: `readers/`.

## Reference (`tables/reference.txt`)

One of the seven +24 logs has a Holy Paladin (`nMqTCFLx9XH31vG6#14`, 1830 s, no death).

| spell | casts | on whom, before what |
|---|---|---|
| Blessing of Sacrifice 6940 | 5 | 4 on a damage dealer at 100 % health for one named hit (Hearty Bellow, Primal Echo, Echoing Maul twice), 1 on the Death Knight for a trash pull; twice right after the paladin's Divine Shield |
| Blessing of Protection 1022 | 1 | the paladin itself |
| Blessing of Spellwarding 204018 | 0 | |
| Lay on Hands 633 | 4 | members at 4, 20, 23 and 100 % health |
| Aura Mastery 31821 | 5 | party-wide hits |
| Anti-Magic Zone 51052 | 1 | Feast of Misery |
| Rallying Cry 97462 | 4 | party-wide hits |
| Spirit Link, Ancestral Guidance | 0 | |
| Earth Elemental 198103 | 2 | the Shaman's own |

## Our stored runs (`tables/ks.txt`, `kt.txt`, `lq.txt`; the cases in `tables/replay_cases.tsv`)

52 stored Blessings of Sacrifice: 24 for a hit that landed, 23 on the tank for melee swings, 5 for a hit that did not reach the member (`ks.txt` and its
siblings count any later spell of the same caster as landed; `replay_cases.tsv` counts the named hit only). Of the 5, one member walked out of a circle around
its caster (Pulverize 1240280), three were Rotten Supplies 1297699 projected on the victim although its script throws at another member, one was a random draw
that fell on others. 69 deaths had one of the paladin's three blessings ready with the paladin alive.

## Corrections

- The projection leaves a circle around the caster out while the member has the time to walk out, as it did a cone; a spell whose script draws a member other
  than the victim is spread over those.
- The external lane orders on the projection without the hits a member leaves, for any lethal damage on a member that is no tank. It waits for an own defensive,
  a heal or an ordered group cooldown that answers the hit, until 1 s (a heal: 2 s) before the member falls. It prefers the external that keeps the member alive,
  skips one its caster would die of, one that takes nothing off the hit, and one an aura (Forbearance) keeps off the member.
- Holy Paladin's Blessing of Protection, Blessing of Spellwarding and Lay on Hands are ordered beside Blessing of Sacrifice.
- Blessing of Sacrifice ends when a redirected hit would take the paladin under 20 % of its health (effect 2), without that damage; it was ended by a budget of
  the paladin's maximum health. The paladin's absorbs now take redirected damage.

## Replay (`tables/replay.txt`, `replay_summary.txt`)

The stored cases through `BotExternalPlan` (test tag `[externalreplay]`). Each case stands alone: the paladin's other members, an own defensive, a heal and
Forbearance are not stored and count as absent. That Rotten Supplies is drawn elsewhere, and the walking speed (7 yd/s), are inputs of the replay.

- The hit the member left: no order. Rotten Supplies: no order for it; two tanks still get one for the melee swings beside it. The random draw is ordered.
- 41 of 69 deaths are ordered. Of the other 28, 5 were never projected and in 23 only Blessing of Protection was ready, for a magic hit or for the tank.

## To read in the next party run

`Group.controller.order` (kind external: `driver_spell`, `cross_in_ms`, `answers`, `waited`), `Group.controller.external_wait` (`why`: own_defensive, heal,
group_cooldown, caster_falls), `Combat.timeline.external` (`staying`, `cross_in_ms`).
