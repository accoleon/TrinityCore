# Twin Fangs timing fixes
Raid finder pull held by `.bots enemyhp <bot> <entry> 100` every ~50 s (both twins), the raid attacking otherwise; encounter 1 (instance 8, difficulty 17) ran 615.1 s and wiped to the enrage (27 deaths).
Timeline: lfr-hold-timeline.txt. submerge 1 162.5, emergence 168.5, submerge 2 350.0, emergence 356.0, enrage (Caustic Rain 1308801 / Sanguine Storm 1313532) 537.5.
Enrage ticks: spells 1308835 / 1313533 are cast from the script every 3 s at each living player (the auras 1308801 / 1313532 are periodic triggers whose damage spells target the whole raid; the script casts the damage spells directly and logs the auras' cast lines). Caustic Rain's globs (1308841) are not implemented. 1313533 hits in telemetry: 703.
The sets stop after the second pair (set schedule is 2 sets per emergence); no set follows the enrage.
Uncoiled Wrath 1308583 scheduling unchanged.
Regression: encounter 2 (raid finder kill, raid attacking) 185.1 s, band 160.2-200.3: in band (lfr-kill-encounter2-ref.txt/.json).
Heroic: not run to the first submerge. Staging twin-fangs-heroic.stage (`instance 3004 heroic`) forms the raid but the groups have no compiled guide for a non-finder run ("advancing by the proximity pack finder"): they clear trash and never pull the twins, also after teleporting the raid beside them. Heroic table values are the retail ones (fill 144500, set 67750, offsets per the task) and are unverified in a pull.
