# i1903lm: the tank code reads each tank's own tools; open audit rows of the Holy Paladin and the Blood Death Knight

Base 011f7969080. No key was run. One party (`den-meta-key24.stage`) fought in the mythic instance (the tank dealt damage in 184 separate
seconds) to check the scripts; its cast rates come from its first pulls and are no comparison with the log.

- `scripts-in-fight.txt`: the scripts in that fight (reader `readers/scripts-in-fight.py`). Saved by the Light absorbs 1,320-3,134 in the lines
  shown; Armory of Light absorbs exactly 20 % of the hit, 4 of the 47 non-melee hits on the paladin; no periodic heal from a beacon.
- `log-readings.txt`: the log's side. Saved by the Light follows 1 + 3 x missing health, about a second apart, on bearers of Beacon of Light or
  Beacon of the Savior. In the cached events 44 absorbs name Armory of Light, the three checked by hand at 20.0 % of the hit.

| audit row | result |
|---|---|
| Saved by the Light 157047 | implemented; seen in the fight |
| Armory of Light 1277443 | implemented; block seen, the parry without a shield not |
| Shared Resolve 432821 | implemented for Devotion Aura only; the armament's modifier no longer raises the whole party's aura. Amounts print cut to whole percent, so -0.99 shows as 0; -3 shows under Aura Mastery |
| Authoritative Rebuke 469886 | implemented; no Cleanse or Rebuke use was checked |
| Beacon of Faith 156910 | implemented; this loadout does not have it, unit test for the percentage only |
| Infusion of Light without a source | the set's four-piece script already grants it from Judgment and Holy Light; not counted again |
| trinket 281215 (1310404) | already scripted; its Critical Strike buff is in the earlier keys' white hits at 4 to 10 applications on the tank |
| beacons' periodic heal | new: it healed on the server, the log has none; no talent in the client data names it; stopped |

Rotation causes, from the three +20 keys of i1903kt:
- Holy Shock: the row for a coming loss of 15 % stood above everything and a tank in a pack always has one; 233 of 267 went to members.
- Shield of the Righteous: it lost those global cooldowns, and Holy Power goes to Word of Glory while a member is projected below 60 %.
- Death's Caress: about half were melee casts for Bone Shield below 6, while the log's player keeps the charges up with Marrowrend (3 of its 106 casts of the two come below 7). The rest tag the gather and stay.

Gather and stand rows of 66, 73, 104 and 581: compiled, spell-checked and parsed by the rotation tests; no such tank has walked a gather yet.

The fight ran with the Marrowrend row at 9 charges or fewer: 17 casts in 184 s (5.5 a minute, the log about 2.2). The row is now below 7 charges;
that value has been booted, not fought with.
