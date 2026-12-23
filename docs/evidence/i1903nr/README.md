# The Lightsmith's party rows against the guide and the logged +24 paladin

Log = nMqTCFLx9XH31vG6#14; ours = the six keys aa ab ac ba bb bc of `docs/evidence/i1903nb`, recorded before the corrections of i1903nd and i1903nk. No party ran on this branch.
One paladin alone stood at dummies for the spell scripts (`one.stage`). A paladin alone does not play the party rows: their effect is a replay (`tables/sim.txt`), not a measurement.

## Causes

| finding | log | ours | cause | change |
|---|---|---|---|---|
| Judgment, whole key a minute | 5.9 | 2.0-4.2 | its row asked `target_projected_hp_pct >= 90` with Infusion of Light; in a row at the enemy that is the enemy's health, so Holy Shock went instead | the party's lowest health |
| Judgment 2.9 s after the last with a Holy Shock between | yes | 3.9-4.5 s at the least | Crusader's Might 196926 shortened Holy Shock on Crusader Strike; its text shortens Judgment by 1.5 s with Holy Shock | script and `spell_proc` |
| Holy Armaments' Holy Power lost | 2 % | 19-28 % | pressed at any Holy Power, below every heal | row above Infusion of Light, at 2 or less |
| Hammer of Wrath per Avenging Wrath | 2.6 | 1.5 (16 of 124 without one) | behind Infusion of Light and Holy Light | own row while Avenging Wrath runs |
| Moment of Compassion on Beacon of the Savior | x1.5 (`tables/moc.txt`) | none | only Beacon of Light and Faith counted | Savior counts |
| Sacred Weapon with Avenging Wrath | paladin and an ally, 18 of 18 | none | not cast | cast |
| Infusion of Light when an armament replaces itself on the paladin | 47 of 56 | none | only a fading armament gave it | given on replacement |
| second bearer of a self-cast or free armament | `tables/free.txt` | nearest / random | - | see below |

## Second bearer (`tables/free.txt`)

No armament went to an ally that bore the same kind already (0 of 58). Holy Bulwark: the tank in 15 of 19; in three of the others the tank bore one, in the fourth it stood 41 yd away
and the bearer 39. Free Sacred Weapon: any ally (the tank 8 of 35). Self-cast Sacred Weapon: a damage dealer 4 of 4. Range 40 yd.

A Holy Bulwark absorbs 1,132k on the tank, 300-390k on another member (`tables/log3.txt`). The logged player aimed 26 of 31 at somebody else, 17 at the Elemental Shaman, which is also the
member it gave most Flash of Light: a choice of its own that gives less. The paladin bears each armament whatever the target, so the Infusion of an overwritten one does not depend on it.

## Beacons (`tables/beacons.txt`, `tables/bearer_worth.txt`)

The log's transfers go to Elemental (856) and Subtlety (756); the tank gets 83, from Beacon of the Savior. In our keys a beacon standing all the time would have transferred, effective k a minute:
Elemental 183, Arms 170, Subtlety 157, tank 82. Tank and Subtlety 239, Elemental and a second dealer 340-353.
Against it: Light's Protection takes 5 % off the bearer's damage, about 365k a minute on the tank and 78k on Elemental, and Glistening Radiance absorbed 251k a minute on the tank.
By amount the tank gains more from a beacon; by need the dealers do (seconds a minute under 50 %: Elemental 1.5, Arms 1.1, tank 0.45; deaths 19, 13, 7). The rows follow the guide and the log.

## Holy Power, whole key a minute (`tables/hp.txt`)

Gained 34.1 in the log, 25-29 in ours (bb 14.9, a key that stopped early); lost 6 % and 7-10 %. Ours has no Holy Power reading and no Infusion or Divine Purpose rows: its counts are reconstructed from the casts.

## A member under 50 % (`tables/under.txt`), seconds a combat minute

Log 4.7: heal 2.9, damage 0.7, nothing 0.7, other 0.4. Ours 4.6: heal 2.2, damage 0.7, nothing 0.6, paladin dead 0.6, other 0.5. Half of ours' damage seconds are Judgment, at the 35 % limit
that i1903nd raised to 60. Most of ab's idle seconds (1660-1705 s) are the Elemental out of the paladin's sight.

## Checks

- Dummies (`tables/dummy-window3.txt`): least seconds between two Judgments 3.5 with a Holy Shock between them, 4.4 without. Sacred Weapon strikes in the 20 s after Avenging Wrath 12-13, before it 2 (`dummy-window1.txt`).
- Not seen on a server: the party rows, the second bearer, the beacons' bearers, the heal choice, Infusion of Light on replacement, Moment of Compassion on Beacon of the Savior.
- The replay does not reproduce the recorded Holy Shock (6.1 for 10.6) or Judgment (6.8 for 4.8); read its direction, not its decimals. It keeps the recorded health.
- Readers read an unpacked key archive and an export of the log (`lg.py`), both deleted.
