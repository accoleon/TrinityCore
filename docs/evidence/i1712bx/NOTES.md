# i1712bx: Stone Breaker and Caustic Deluge (The Twin Fangs 3421, raid finder)

## DB2 and reference logs
- 1288538 Stone Breaker: 1.5 s cast (CastingTimeIndex 16), effect 0 DUMMY at TARGET_UNIT_DEST_AREA_ENEMY 3.5 yd,
  MiscValue 1310371. SpellXSpellVisual 514868 -> SpellVisual 179755: event PrecastStart on the caster -> kit 261183
  (SpellVisualAnim 428688, Ithraz's slam animation); event Cast at the area target -> kit 261167 (model attach
  613496 / effect name 38629 at the point, sound 351948). No spell in the Stone Breaker set carries a visual that
  marks the point before the cast; no other spell named Stone Breaker exists (1288538, 1289092, 1289153, 1289154,
  1310371).
- 1310371 impact: visual 188890 -> kits 261164 (model 613495 + anim 428677 + sound) and 261166 (camera shake 84).
- 1289153 (unsoaked): visual 179757 -> kits 261168 (camera shake 86, models 613497/613498) and 268162 (sound).
- Kit 261160 (model attach 613493, effect name 31689, attachment 34) is the only kit of this range with no
  SpellVisualEvent: a kit the server plays itself. Played on a World Trigger 22517 at each slam point
  (copies H/I) it showed nothing visible; reverted.
- Reference vNkXcCVTYx2p8BZD#1: 1288538 begins at 27.5/31.0/34.5 and 103.7/107.2/110.7 s (three separate
  casts 3.5 s apart, as our script); 1289092 n=5 (the first slam of set 1 struck nobody).
- Retail guide (c_nOTzW1sJ0 354.5-357.5 s, 4 fps, retail4.jpg): one bright white disc with a light pillar at the
  slam point for about 1.25 s, then Ithraz's head slams it; the next disc appears at the next point. One marker
  per cast, shown during the cast.
- Envenomed 1310360 per Caustic Deluge in all 6 stored raid finder kills: 11 (the application tick + 10
  periodic ticks at 500 ms); one kill's last Deluge 7 (kill ended).

## Ours before
- Stone Breaker was a fake cast (BeginCastAt logged and scheduled the impact): no SMSG_SPELL_START, so no cast
  bar, no precast anim on Ithraz; the impact was a triggered 1288538 at the point.
- Envenomed 10 or 11 per Deluge: a middle tick missing (pull 1 12.5 s and 91.5 s); 1289237 hits = Envenomed count.
  1289237 is DefenseType 1 (magic), single target; WorldObject::MagicSpellHitResult gives a caster at the
  player's level modHitChance 96 (4% miss). 108 of 112 ticks hit in the 3 mid pulls.

## Pull tables
Mid (c1b7c3325c: real cast only), instances 1-3:
| pull | kill s | deaths | Deluge 10 s / 86 s | Envenomed per Deluge | 1289092 set 1 / set 2 | unsoaked |
|---|---|---|---|---|---|---|
| 1 | 187.5 | 0 | Vlaetheika / Dalitha | 10 / 10 | Dalitha 3 (+Vlunoua 1) / Vlaetheika 3 | 0 |
| 2 | 192.3 | 0 | Dalithb / Dalithb (no swap) | 11 / 11 | Vlaetheikb 2 / Vlaetheikb 3 | 1 (29.0 s) |
| 3 | 186.2 | 0 | Vlaetheikc / Dalithc | 11 / 10 | Dalithc 3 / Vlaetheikc 3 | 0 |

After (5ff1b627f4), copies D/E/F, instances 6-8:
| pull | kill s | deaths | Deluge 10 s / 86 s | Envenomed per Deluge | 1289092 set 1 / set 2 | unsoaked |
|---|---|---|---|---|---|---|
| D | 168.1 | 2 (Submerge 1308556 at 2:42) | Dalithd / Vlaetheikd | 11 / 11 | Vlaetheikd 3 / Dalithd 3 | 0 |
| E | 171.2 | 0 | Vlaetheike / Dalithe | 11 / 11 | Dalithe 3 / Vlaetheike 3 | 0 |
| F | 160.1 | 0 | Dalithf / Vlaetheikf | 11 / 11 | Vlaetheikf 3 / Dalithf 3 | 0 |
telemetry --ref: 1289237 22 hits each (ref 22), Envenomed 22/22 ok, 1288538 casts 6/6 starts 27.5 s ok,
1310371 0.78/1.22/0.87, Clotted Bolt and Concentrated Spittle 0. Pull F is 0.1 s under the 160.2 s band floor.
Full output: after-encounter-{5,6,7}-ref.txt/.json, mid-encounter-{1,2,3}-ref.txt/.json.

## Pull 2's missed swap
The roar knocks Ithraz's tank 5.6 yd back (StoneBreakerRoar, 7/7 speed) from a 3.5 yd slam; Vlaetheikb landed
idle ('knockback_landed ... motion 5 spline false') and was still out when the 1.5 s cast ended, so slam 1
struck nobody, the set left 2 stacks and tank_swap 1289092 stacks 3 never fired. The guide line is now stacks 2;
the soak set's gap_ms 2500 spans the 2 s between slams, so the swap still waits for the set's end.

## Stills (archive stills/)
- before-stone-breaker-i1712br.png: the i1712br take at 76 s (only a small ring under the tank at impact).
- after-stone-breaker-castbar.png / after-stone-breaker-head-slam.png: 'Stone Breaker' cast bar under Ithraz's
  frame; Ithraz's head comes down on the platform at each slam (sb2.jpg / sb2crop.jpg contact sheets).
- retail-stone-breaker-marker.png: the retail disc + pillar at the slam point.
- Open: our point still has no disc during the cast.
