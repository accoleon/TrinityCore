# i1712bw: Coiling Ichor and Congealed Gore (The Twin Fangs 3421, raid finder)

## Pool visibility (Congealed Gore 1292505, areatrigger 42634)
- Server side the pools exist: 42 `pool at the ichor's bearer` lines over pulls 2-4, each an areatrigger 42634 with
  SpellXSpellVisual 517013 (the cast's own visual; `areatrigger_create_properties` SpellForVisuals NULL).
- Client data (data-71423, read with the ad-hoc layouts in the archive's `sve.py`/`kite.py`): SpellVisual 181139 has two
  SpellVisualEvent rows: AreaTriggerStart(9) -> AreaTriggerEnd(10) on the areatrigger, kit 263534; Cast(3) -> OneShot(13),
  kit 263598. Kit 263534 (Flags1 0x20000) has **no SpellVisualKitEffect row** (encrypted sections included), so the
  spell visual draws nothing on the pool. The ichor's own kit 262511 has two model attaches and a sound.
- Of the 7 areatrigger-start kits in the client with Flags1 0x20000 and no effect, the one with a sniffed create-properties
  row (1532, Executioner's Strike 149943) carries DecalPropertiesId 82. Our 42634 row is project-made (VerifiedBuild 0)
  with DecalPropertiesId 0: the client has nothing to draw. Retail's decal id for 42634 is in no source available here.
- Stand-in (proposed): DecalPropertiesId 82, the decal sniffed on 1532 Executioner's Strike, 29999 Cursed Wax and
  32026 Lingering Influence. Stills: before (`pool-t5` at 22:25:34, pools at Tukriachelk in view, none drawn); after
  (`after-pool-t1`/`pool-t5` 22:36, `pool-late` 22:37:59 at t=142 s: dark purple pools spread over the platform). Colour
  is the stand-in decal's, not retail's dark red.

## Pool size, lifetime, tick
- 1292505 DurationIndex 4 = 120000 ms. Radius 4 yd: areatrigger shapes are server-side data with no DB2 source; unchanged.
- 1292552: EffectAura 3 period 1000 ms (DB2; the reference kill shows one player's ticks 0.9 s apart, 100.5 -> 101.4 s),
  EffectAura 33 -50% speed, EffectAura 260.

## Coiling Ichor ramp (1290878 from areatrigger 42488)
- Reference vNkXcCVTYx2p8BZD#1, unmitigated per tick after each application (54.0 s and 130.2 s volleys):
  23457, 23457, 25589, 27721, 29854, 31986, 34119, 36251, 38384, 40516, 42649, 44781, 46914 -> tick n deals
  1 + (n-1)/11 of the first. Hits per tick fall 30 -> 7 (7 bearers) as the area tightens.
- Ours before: flat ticks (mean taken 16.7 k, max 21.4 k); after: mean 22.4 k (x1.34; reference weighted mean x1.336),
  max 40.9 k. The area's radius now shrinks 8 -> 2 yd over 12 s (override scale curve; end scale 0.25 proposed - the
  tooltip's `$1290814a1` is 0 and the radius has no DB2 source).
- Remaining 1290878 gap (0.62-0.76): hit counts 294/251/237 vs 332 - the bots leave the bearer at once; retail players
  stay stacked for the first ticks (26-30 hits per tick).

## Bot side
- Guide line: `hazard 1290814 aura 1290878 area_yd 8` (dungeon_guides/the-venomous-abyss.guide). The controller's spread
  plan (BotPositionOrders.cpp:222 -> BotPositionPlanner.cpp ChooseSpreadSpot) scores `travel + SpreadCentreWeight x
  distance to the boss` and caps the walk at SpreadMaxCentreYd: bearers spread near the boss, not to the platform edge.
  An edge walk exists only for an `arena` circle with a rule of >= 30 yd (BotPositionPlanner.cpp:107), which does not fit
  the triangular ring. Pool distances from the centre pool (605, 2): `pool-places.txt` (30-84 yd; corner tips 72-84 yd).
- Bots avoid the pools (generic harmful-areatrigger hazard): Congealed Gore 23-36 hits on 6-12 players per pull vs 38.
