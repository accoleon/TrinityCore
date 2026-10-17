# Item 531 - spellclick npcflag (slice-spellclick531)

Migration: `sql/updates/world/master/2026_10_16_05_world_spellclick_npcflag.sql` (data only, no C++).
Classifier: `census.sql` (re-runnable on a TDB import); exceptions: `exceptions.tsv` (159 rows); `accept.check`.

## Numbers
- Before: flagless spawned = 313 (grp1 34 / grp2 33 / grp3 118 / grp4 128).
- Flagged: grp2 33 + grp3 118 + grp4 3 (26572 Kor'kron War Rider, 31137 Frostbrood Skytalon, 37968 Argent Hippogryph) = 154.
- After (restart, `updates` row applied): 159 = `wc -l exceptions.tsv` (160) - header. grp2 and grp3 flagless: 0.
- grp4 exclusions: 125 `carrier` (vehicle_template_accessory has the entry). 0 quest-ungated / scripted / event
  remained after carrier (carrier takes precedence in the CASE; rerun with it reordered to see overlaps).
  cpp_hits is empty: the only `rg` hit (26572) is a SPELL_TRANSLOCATION enum in eastern_kingdoms.cpp, not a creature.
- `check` verdict ok; Server.log ASSERT count 0.

## Client spot checks (slice client Andra; harness: `.wth do target` + SetBinding F9 INTERACTTARGET + key F9)
- Needs: close the "What's New" modal (click 639,535) or keys go nowhere; teleport the char with
  `.bots teleport Andra creature <entry>` ONLY while it is offline (client closed, online=0), then launch.
  The client-typed `.go xyz` never worked (chat input lost). Slice conf got `Logger.spells.click=2,Server`
  (configs/ only, not committed) to see CMSG_SPELL_CLICK.
- Group 3, 45435 Earthen Ring Gryphon (spell 91271):
  before (npcflag 0): F9 on target -> 0 lines for 91271 (no CMSG_SPELL_CLICK).
  after: `CMSG_SPELL_CLICK from Andra on Creature-0-1-0-0-45435-... -> 45435` + `HandleSpellClick 45435 spell 91271: handled true`.
- Group 4 (all on map 571, none on map 0/1): 26572 is hostile to the Alliance char (red plate, F9 = interface action failed);
  37968 not visible where the teleport landed (target exists:false); 31137 targeted but F9 produced no CMSG_SPELL_CLICK
  (probably hostile/out of interact range, not diagnosed). NOT proven: a real group-4 click. No before/after pair for group 4.

## Left
- A group-4 spot check with a friendly, in-range, player-faction vehicle (check faction/IsHostile first; try
  right-click on the unit, or move next to it) and a before/after pair.
- Quest-ungated/scripted/event reasons never fire because all 125 are carriers; if the carrier rule is judged too broad
  (many look like plain mounts, e.g. 29358 Frostworg, 305 White Stallion with courier NPC passengers) the user should decide.
