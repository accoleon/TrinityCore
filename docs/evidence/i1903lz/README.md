# Den of Nalorakk: passages past packs the party does not fight

## What the seven +24 logs do

Every party has a Rogue. Seconds since the key's start; nothing woke at any of these passages.

| log (fight) | the room below the stairs (spawns 11000468, 11000452, 11000493; never fought) | the causeway pack (11000460, 12197000-12197003; fought later with Nalorakk) |
|---|---|---|
| nMqTCFLx9XH31vG6 (14), the reference | 1269-1276 s. Rogue: Stealth at (4568,-4904), Sprint, Distract from (4643,-4885). The others visible along the south side: Death Knight (4593,-4913), Paladin (4580,-4913), Warrior (4604,-4913) take falling damage there at 1270-1272 s. No Sap, no Shroud | Stealth 1344 s, Shroud of Concealment 1346.4 s at (4780,-4868), Sap on a Loyal Saberfang 1348.3 s from (4798,-4864); Rogue (4829,-4861) and Paladin (4836,-4858) through at 1352 s, the tank opens the next pack at 1351.9 s. 5.5 s |
| Rq8vjW6TXLaMwYPA (1) | Stampeding Roar 1166 s, Sap on a Stormbound Mystic 1171.5 s from (4616,-4906), Druid in Prowl | one Shroud from (4705,-4877) past the Totemcaller pack as well, 1189.4 s; Sap on a Totemcaller 1191.6 s, Distract 1195.4 s from (4793,-4863), Sap on a Saberfang 1196.4 s; through at 1199.8 s |
| 36Q9x2WAbDnG4rBv (28) | Stampeding Roar 1184 s, Sap on a Mystic 1188.5 s from (4609,-4905) | Shroud 1206.8 s, Sap 1208.2, Distract 1214.2, Sap 1215.2; through at 1219 s |
| 1gtpwxF3DGCTaXhP (10) | Stealth 1171, Sap on a Mystic 1175.5 s | Shroud 1191.7 s, Sap 1194.3, Distract 1198.1, Sap on the pack's Mystic 1199.1 |
| 87RHznXKB94bpfDg (57) | Stealth 1156, Sap on a Mystic 1158.6 s | Shroud 1173.9-1186.9 s, Sap 1175.9, Wind Rush Totem 1179.6, Distract 1180.4, Sap 1181.6 |
| CX2H3BzaRfc6gykG (6) | Stealth 1202.8, Sap on a Mystic 1204.5 s | Shroud 1221.7-1236.7 s, Sap 1223.7, Distract 1228.9, Sap on the pack's Mystic 1230.7 |
| GLnc8tjfHygRvNd4 (13) | Stealth 1229.1, Sap on a Mystic 1230.9 s | Shroud 1243.8-1257.6 s, Sap 1246.2, Distract 1251.0, Sap 1252.3 |

The Druids of the other six logs cross the open parts in Prowl after Shadowmeld. No log uses an invisibility potion or Mass Invisibility. Off
this route, three logs also use a Shroud at about (4488,-5516), 755-805 s. The logs give positions only with casts and damage, so a member's
place between two of them is not known.

## The server's side

| what | server | verdict |
|---|---|---|
| Shroud of Concealment 114018 / 115834 | 15 s, 360 s cooldown, applied every 500 ms within 30 yd; ends for a member on damage, attack, cast, loot, item use, and outside the radius (`spell_rog_shroud_of_concealment`) | as DB2 |
| seen under Shroud | stealth 400 + 5 per level: only within the creature's combat reach | no change |
| seen in Stealth (the Rogue under its own Shroud too) | stealth 20 + 5 per level: about 1.5 yd and 1.5 yd per level the creature is above, plus its reach, in its front half | no change |
| Distract 1725 | 10 s, 10 yd, turns creatures out of combat, usable in Stealth | as DB2 |
| aggro radius, unconcealed | about 16.5 yd centre to centre; the nearest visible members in the logs pass at 16-18 yd | no change |

## The ways

- Below the stairs the navmesh leads through a gap 15.7 yd from 11000493. The logged party jumps the low barrier south of it instead; that
  way passes at 18 yd or more, so it needs no ability and a party without a Rogue has it too. Sap on 11000493 is the second means.
- No way of any radius from 6 yd up leads round the causeway pack. The way follows the north edge, 4.6 yd from the nearest, under Shroud of
  Concealment, with the pack turned away by Distract. A party without a Rogue, or with Shroud on cooldown for more than 20 s, pulls the pack.
  All seven logs have a Rogue, so none shows another means there. A real player in the party closes both passages: the lane walks bots only.

## The check

Staging: `den-meta-key20.stage` in four copies, then `after-sentinel.stage` (Sentinel of Winter and the earlier pulls dead) once the keystones
run. The rows of the last check are in `passages-check.txt`; `Kedrel*` is the tank, `Tethou*` the Rogue.

| check | way through the causeway pack | first passage | second passage |
|---|---|---|---|
| 1 | the middle, no Distract | 3 passed | 1 passed, 2 woken: the Rogue, which has only its own Stealth, was seen 1.7-3 yd from a creature |
| 2 | north edge with Distract, first point beside the stairs | 4 passed | 4 woken: members stopped at (4793,-4864.5), where the navmesh has no way on, until Shroud ended |
| 3 | north edge with Distract, down the middle of the stairs | 3 passed (7.6 s, nearest 18.0 yd) | 3 passed (8.6-9.2 s, nearest 4.6 yd), nobody in combat, the pack never hit |

The fourth copy of checks 1 and 3 reached neither passage: it was using the dungeon's teleport object when the staging moved it, and the
object's crossing then set it down in the first area.
