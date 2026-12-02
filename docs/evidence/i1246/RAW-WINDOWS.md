# Raw windows for docs/evidence/i1246 (item 1246)
Archive: stacks/evidence-archive-2026-12-02/docs/evidence/i1246/

Run 3 (binary 823f0cc699, the acceptance run: `observe slice-i1246 check --since-boot acceptance.check` 23/23 PASS):
- cc6600f59df26253cecc9b55eba400c4  Server-run3.log - Glacial Tomb hit 31882, summoned 31876, destroyed/freed 86989; Cryo Surge tick 33063;
  Snowdrift ground fallback 109919, areatrigger 40505 created 109920, entered 110008, left 110185; Harsh Winter 44242 created 82391,
  entered 82395, left at the Squall's death 114149; Poison Spear Volley 185620; first Spell::prepare per spell 28902 (1241226),
  30468 (1309919), 30574 (1241463), 33048 (1239860), 33877 (1240280), 61766 (1296518), 82353 (1309947), 109918 (1266178),
  182819 (1246986), 187088 (1247030)
- 78d598548b7988ad408026a038dfcae1  bots-events-run3.sqlite - Combat.damage.taken rows for 1239871, 1309964, 1247030, 1265400, 1241464, 1240280
- 5cfe192580bc4b13aaca75da13e9c3d5  check-run3.txt - the PASS table

Runs 1-2 (binary 7ba2e4a94f, before the Snowdrift ground fallback):
- 6d1df52e560290edcabaee8f375aa63e  Server-run2.log - "AreaTrigger (... Id: 40505 ...) not created. Invalid coordinates" after the 1266178 prepare at 239146
- c737da76897126a5356b200d880759f9  Server-run1-part2.log
- 3fc3d64dd689437489464dd0a6a43007  Server-run1-part1.log
- b4cd9c507842f20d00b4f9d761c56d25  bots-events-run1-2.sqlite

Run 4 (binary 0b1fd5dacb: Harsh Winter 44242 at 10 yd, 1309951 on every unit inside; acceptance.check 27/27 PASS):
- a8d2d203f687371353a92e0c6685334d  Server-run4.log - areatrigger 44242 created 119798; The Winter Squall (entry 250478) entered,
  1309951 present true 119814 / 128313 / 142617, left at its death 170157 / 181500 / 196583; Kbmagea (entry 0) entered 1309951
  130729, left 132144
- 2e54ff922790d7a29bfe20fd33a6e2f1  bots-events-run4.sqlite - Combat.rotation.idle why=158 (SPELL_FAILED_VISION_OBSCURED) rows on
  The Winter Squall; 1309964 Combat.damage.taken rows; the Squall kills
- 37d2b1d5dc1d06794f38e27e537d1d73  check-run4.txt - the PASS table
