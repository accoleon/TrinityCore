# Raging Squall at Sentinel of Winter, and who wakes the pack on the stairs (Den of Nalorakk, +21)

Final revision bc6df739f73. Readers: `python3 -I readers/run.py READER ARCHIVE` (`RUNS=9` reads one server run of the archive, `WINDOW=1` each
play to its end); the log readers through `uv run --no-project --with click`. The archive is in `RAW-WINDOWS.md`.

| round | server run | revision | parties | |
|---|---|---|---|---|
| one | 3 | 90e2c163b59 | oa-og Sentinel, qa-qn stairs | |
| three | 5 | abb6f1dfa80 | the same | ended at 360 s, the Sentinel fights not over |
| five | 7 | bc6df739f73 | the same, qj not begun | a party line of the stage timed out, which ended the round: Sentinel fights and ql not over |
| six | 8 | bc6df739f73 | ph-pn Sentinel, four pauses of 0.4 s in each squall | whole |
| seven | 9 | bc6df739f73 | oa-og Sentinel, qj, ql stairs | whole |

Rounds three and five play `one.stage`, round six `two.stage`. `MapUpdate.Threads` was 4 in rounds one to five (21 parties; world tick median 13 to 19 ms) and 8 in rounds six and seven.

## Stored logs

- `squall-logs.txt`, 66 casts of 19 logs: no player struck; the cast takes 2.99 to 3.08 s. A player has moved 1 yd after a median of 1.2 s, is out of
  the circle at its own place after 2.1 s and goes 10.8 yd. 1 of 328 stood still. The core's 3 s, 4 yd and spots at the begin agree.
- `rider-logs.txt`, `rider-casts.txt`: 43 of 45 mounts 245146 are struck first by the tank; the rider's strike 1311572 hits the tank 1423 times, another player once.

## Causes and changes

1. The bots read the spots at their next scan, not at the cast's begin: in i1903wf dj the Guardian had run 6.2 yd in between. The script hands them over
   (`spell_sentinel_raging_squall::OnPrecast`). Poison Spear Volley, the only other cast with stored spots, did so already.
2. A cast was finished under a strike the escape was not chosen for, and below 20 % of the boss's health under any (dj, Restoration Shaman):
   `BotHazard::OutOfStrikesAfterCast`.
3. The bearer of Cryo Surge kept its place through a squall (round one, od): `BotHazard::StrikeMovesBearer`.
4. A walk out led through another spot (i1903vn pc, pe), and was begun again after a Charge had broken it off (round three, qa): `EscapeSpotUsable`,
   `BotPlaceOrders::Ask`, the kept spot, and the gate `breaks_escape` in the rotation.
5. The Warbringers' riders 245148 came into combat by noticing whichever member stood near as the mounts arrived. No walk of the healer woke them. A vehicle's
   accessory now fights from its vehicle's first moment and stops with it (`Creature::AtEngage`, `CreatureAI::_EnterEvadeMode`).
6. A member's leap struck mounts the tank had not struck (round one, qf): `LeapStrikeAllowed`.

## Results

| | archives | round one | final revision |
|---|---|---|---|
| Raging Squalls with a member struck | i1903wf 4 of 40 (19 strikes), i1903wa 0 of 55, i1903vx 0 of 54, i1903vn 3 of 56 | 1 of 21 | 0 of 45, 21 of them paused; against i1903wf p = 0.045 |
| members out of their own spot, seconds, median / p90 | 0.92 to 1.05 / 1.20 to 1.65 | 0.99 / 1.21 | 0.90 / 1.17, paused 1.25 / 1.89 |
| Warbringer riders brought into combat by a member other than the tank | 23 of 146 (42 keys) | 0 of 63 | 0 of 57 (all rounds 0 of 165, p < 0.0001) |
| packs woken by a member outside an order | 0 to 1 a set, by standing still | 1 (od, see below) | 0; the other notices are Magma Totems 248666 summoned in the fight |
| Sentinel of Winter's kill time, median | 206.5 to 237.5 s; logs 167 to 256 s, log 22980036 185 s | 199 s of 7 | 196.5 s of 14 (193 to 202) |
| deaths in the window | | 2 of 21 plays | 3, all in one play of 28 (qa); its end is not known |

The final revision's 28 plays: 14 Sentinel (rounds six and seven) and 14 stairs (12 of round five, qj and ql of round seven). qa is one of them and did not finish: the end of the round unloaded its
instance at 210 s with the pack alive, Blood, the revived Holy Paladin and Arms standing. Its three deaths are at one moment, qa
127.5 s (13:24:55): Arc Lightning. No death follows a server stall (`stalls.txt`: 12:55:17 and 13:22:45, 1.1 s each, before the fights).
`strikes_unheld` refused a leap 14 times on the final revision; `breaks_escape` never acted. Deaths in full: `tables/deaths.txt`, `tables/dths.txt`.
The paired tests compare staged plays with whole keys and with one another; they are no proof that the rate of deaths changed.

## Not proved

- i1903wa zm: the paladin died because one Flash of Light on the tank outweighed the tank's threat on the two mounts it had just drawn. Not changed.
- Arc Lightning 1297778 killed 2 members in round three (qb) and 3 in round five (qa): one of two Stormbound Mystics finished its cast (qb: the ordered kick was out of range; qa: the kick orders are for one caster only, the other was not followed). The same
  death is in `i1903vw-stand` (fc). Not changed.
- Round one, od 195.8 s, before the Sentinel: a Primal Storm Elemental 77942 was noticed by three Frostfangs 241874; they went home, and one woke on the Holy
  Paladin at the place it had been given while they fought: the test of a place leaves out creatures in combat. Nobody died. Not changed.
- The gates `breaks_escape` and `strikes_unheld` and changes 3 and 4 are covered by their rule's unit tests or by reading; only `strikes_unheld` is seen acting.
