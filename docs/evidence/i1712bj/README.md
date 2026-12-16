# Item 1712: Restoration Druid, Restoration Shaman and Guardian Druid damage against vNkXcCVTYx2p8BZD#1 (The Twin Fangs 3421, raid finder)

Slice `i1712bj`, base bots 9b029a59af. Each wave: three concurrent raid finder raids from
`docs/reference/wcl/3421-raid-finder-twin-fangs.stage` (`stage-library compose`, `worldstate 31740 5`), auto strategy; the
75 bots deleted after the restart and re-created (`created` x75) before every wave; one pull per raid, no re-pulls.

| wave | build | encounters | change |
|---|---|---|---|
| before | 9b029a59af | 1 2 3 | - |
| after 1 | 0a55e5de56 | 4 5 6 | Lunar Beam 414613 target filter; Restoration Druid raid damage rows; Restoration Shaman no Chain Lightning in a raid |
| after 2 | c35e8ee530 | 7 8 9 | + Restoration Shaman raid Chain Heal filler |

`gap-table.txt` (`gap_table.py`): per pull kill time, raid damage, deaths, raid healing; per spec damage and healing per
player and per ability k/s, casts/min, mean hit against the reference player(s). Per pull: `<wave>-enc<N>.txt|json`
(`telemetry i1712bj encounter N --ref`). Check: `fix.check`.

## Causes

- Restoration Druid: the rotation's damage rows cast Starfire 197628 (5.6/min, 11.5 k/s), Sunfire and Moonfire kept on both
  bosses (6.5 + 4.8 k/s) and Starsurge (5.8 k/s) whenever no member was at 90 percent or less. No raid finder Restoration
  druid of the ten ranked kills casts Starfire (`wcl-ref casts --kills 10`); Wrath 1.5/min, Moonfire 1.1/min median of the
  few that cast any damage spell. In a raid the four rows are now off; Wrath is the filler.
- Restoration Shaman: Chain Lightning 188443 on 2+ enemies (the two bosses stand together) took 18.3 casts/min, 35.5 k/s;
  no Restoration shaman of the ten ranked kills casts it. Off in a raid. The shaman then spent the same free global
  cooldowns on Lightning Bolt (25/min, after 1): the Chain Heal row needed 3 members at 90 percent, so Chain Heal ran
  ~7/min against 14.2 (reference) and 11.4 (median of 14). In a raid Chain Heal is now the filler from 3 members at
  95 percent while mana is 30 percent or more.
- Guardian Druid: Lunar Beam's area damage 414613 hit the beam's own target as well as 1270292 (94-105 hits of 414613 to
  49-55 of 1270292 per pull); the tooltip gives 414613 to up to 5 *other* enemies. `spell_dru_lunar_beam_damage` drops
  every enemy carrying the caster's 1270292 and caps the rest at Lunar Beam effect 2 (5): 50-53 hits after.
  The rest of the gap is cast rate: the reference player cast no Incarnation and no Lunar Beam and Mangle 6.0/min,
  Thrash 7.9/min; ours run Thrash/Mangle every ~2 s in Incarnation (Mangle charge recovery -50%) and 4.7 s outside, plus
  the Answered Calling resets of Wild Guardian, per-hit equal to retail (Mangle 42-43k vs 41k per cast).
