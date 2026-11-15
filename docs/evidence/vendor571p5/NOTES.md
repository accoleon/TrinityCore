# Item 571 p5: indoor critical bot walks out or hearths

Query (bots-events.sqlite in the slice's logs/worldserver):
    select e.id, datetime(e.t/1000,'unixepoch','localtime'), b.name, e.type, e.payload from event e
      join bot b on b.guid=e.guid where e.subsystem='Items' and e.feature in ('vendor','repair','sell')
      and b.name in ('Fanley','Phillip') order by e.id;

Fanley (hearth branch; no outdoor spot recorded, bot logged in on the tower top):
- 9606 hearth why=no_outdoor_spot result=0 at (-11130.8, 550.5)
- 9639 hearthed map 0 (-10653.3, 1166.4, 34.9) ms=10151, outdoors=false (read right after the teleport)
- 9640 abandoned why=no_repair_vendor (same stale IsOutdoors read; the next check summoned)
- 9665 critical durability_pct=0 sellable=11 bags=4
- 9678 seated; 9679 repaired how=mount copper=505; 9680 sold n=11 copper=975; 9681 done; 9682 dismounted
Phillip: 9630 hearth result=0, 9639/9654 hearthed, 9671 critical, 9700 seated, 9701 repaired copper=485, 9702 sold 836, 9704 dismounted.

Walk-out branch did not fire: neither bot had an outdoor spot (login directly on the tower top), so
`HaveOut` was empty and no walk_out was attempted. It is untested on live data.
No yak summon repeat: one critical per bot (grep count of a second critical = 0).
The hearth landing read IsOutdoors() false immediately after the teleport; the area flag updates on the next
map update, so the vendor search ran once and logged no_repair_vendor before the next check's yak summon.
Slot 14 (cloak) has no durability and is excluded from the check.
