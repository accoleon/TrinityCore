# i1903sek: lost seconds and rune amounts of set i1903zbd-set22

Read from the archives of i1903zbc-set22 and i1903zbd-set22; no server run, not compiled.

## `mplus-compare kills --ours zbd.sqlite`: intervals by phase

```
== By phase: damage, the intervals to the first blow, the stand and the last kill, deaths
source: damage a second, thousands: all damage on creatures from the phase's begin to the next one's, over the seconds with a blow (gaps up to 5 s closed)
source: s last kill to begin: from the last death before the phase's begin (the first: the key's start) to the begin; s to the stand: from that death to the stand (a boss has none); s begin to end: the phase's own length; controller: seconds from the tank's arrival at the marked point to its chain's `stand` row
source: phases: the route's `phase` lines in the dungeon guide. A phase begins at the first blow on a creature it marks and ends at the last death of one; a gather's stand begins at the first second from its begin at which the tank is within 10 yd of the marked stand point; a way runs from the end before it to the next begin
source: Deaths: Deaths/Friendlies; death.died; those of all runs over the runs

-- Places
phase                  logs  keys  damage k/s log    ours              s last kill to begin log  ours              s to the stand log  ours               s begin to end log   ours                 controller's stand order, s after arrival  deaths log  ours
first gather             18    14  3761 (3424-4180)  3707 (3596-3923)  14.2 (12.3-15.2)          13.2 (11.3-15.6)  31.2 (25.7-36.4)    32.3 (29.0-34.4)   86.1 (81.3-97.1)     86.6 (82.5-91.1)     0.8 (0.3-1.0)                              0/18        0/14
second gather            18    14  2270 (2085-2707)  2062 (1800-2162)  9.2 (6.9-11.7)            27.1 (18.0-33.3)  22.3 (18.9-25.3)    36.5 (30.5-48.6)   80.6 (72.0-93.8)     87.6 (71.4-95.8)     1.2 (-3.6-3.6)                             1/18        7/14
third gather             18    14  331 (181-406)     802 (644-913)     22.0 (18.0-27.0)          27.5 (23.2-31.0)  51.2 (45.9-60.2)    63.1 (56.4-100.9)  113.5 (86.8-140.6)   102.7 (96.6-116.2)                                           -  1/18        0/14
The Hoardmonger          18    14  1137 (936-1270)   1029 (981-1073)   51.2 (48.8-54.2)          43.4 (16.0-61.9)                   -                  -  216.3 (200.5-232.2)  222.1 (215.9-230.3)                                          -  2/18        5/14
valley                   18    14  3039 (2844-3221)  2894 (2829-3171)  14.8 (13.1-17.2)          17.5 (15.1-20.1)  31.8 (22.8-60.9)    33.2 (24.9-47.3)   97.6 (88.8-105.5)    100.2 (87.0-121.7)   1.0 (0.0-11.9)                             1/18        1/14
snow field               18    14  3317 (2886-3915)  2896 (2623-3185)  14.2 (11.1-15.9)          25.6 (12.5-28.9)  46.9 (36.4-54.9)    73.8 (70.2-81.5)   122.9 (110.3-142.3)  148.9 (140.9-159.3)  4.7 (0.6-10.3)                             0/18        1/14
snow field 2              7     3  2618 (2055-2753)  1823 (1702-2326)  4.1 (2.3-5.6)             4.1 (2.6-7.4)     31.9 (14.2-38.6)    29.2 (23.5-40.8)   82.1 (72.9-88.9)     124.8 (101.3-136.1)  9.6 (5.1-11.3)                             2/7         2/3
snow field 3              1     0              1550                 -                       9.4                 -                10.7                  -                 79.3                    -                                          -  0/1            -
ridge                    18    14  1907 (1747-2124)  1613 (1263-1776)  15.3 (11.3-21.5)          41.7 (28.8-50.2)  32.4 (23.7-36.6)    68.2 (56.3-169.0)  182.4 (106.4-233.6)  169.1 (163.1-185.6)  -1.0 (-99.0-0.4)                           2/18        3/14
Sentinel of Winter       18    14  1407 (1209-1681)  1236 (1110-1270)  34.8 (26.6-38.9)          41.2 (33.3-50.4)                   -                  -  203.8 (188.1-220.1)  223.1 (211.4-234.4)                                          -  1/18        2/14
stairs and causeway      14     4  1533 (67-1895)    2027 (1940-2086)  33.0 (21.3-35.2)          33.8 (33.5-34.2)  41.5 (39.4-41.8)    42.2 (41.8-42.3)   67.2 (54.9-169.6)    59.3 (57.9-61.8)     0.7 (0.5-0.9)                              1/14        0/4
stairs and causeway 2    17    14  2049 (1846-2212)  2596 (2505-2673)  57.2 (9.9-60.5)           65.7 (30.6-70.3)  59.5 (11.6-64.7)    74.8 (56.5-77.2)   96.6 (87.6-122.4)    76.4 (74.2-79.2)     0.5 (-9.0-0.8)                             3/17        0/14
Loa Speaker Nanea        18    14  642 (564-753)     578 (536-678)     7.9 (4.8-14.1)            16.2 (15.3-17.1)  14.9 (9.8-67.5)     35.6 (34.3-37.1)   81.7 (77.4-91.8)     79.9 (72.1-88.0)                                             -  3/18        3/14
Nalorakk                 18    14  1236 (836-1290)   1131 (1009-1183)  28.3 (26.4-35.7)          46.9 (44.9-51.5)                   -                  -  195.3 (178.3-224.7)  210.1 (206.3-224.1)                                          -  4/18        0/14
ridge 2                   1     0              2149                 -                       1.9                 -                 8.6                  -                 61.4                    -                                          -  0/1            -
stairs and causeway 3     1     0              1648                 -                       5.8                 -                 7.7                  -                 96.1                    -                                          -  0/1            -
first gather 2            1     0              2589                 -                       4.5                 -                 6.9                  -                 70.7                    -                                          -  0/1            -
```

## Rune of Unleashed Fire 1263002, Lingering 1287665 and Self-Mending 1287908 by log (`mplus-compare heal-hits`)

```
log 24504698 (2026-11-03T10:47:47.000Z)
-- DeathKnight-Blood: heals
1287908  Rune of Self-Mending              1.10       0.35       6051       18153   3.00             0.36              1
-- DeathKnight-Blood: spread of the plain heals
-- Paladin-Holy: heals
1287908  Rune of Self-Mending              1.24       0.11       6916       24732   3.58             0.76              2
-- Paladin-Holy: spread of the plain heals
-- Rogue-Subtlety: heals
1287908  Rune of Self-Mending              1.38       0.55       5764       18082   3.14             0.67              2
-- Rogue-Subtlety: spread of the plain heals
-- Shaman-Elemental: heals
1263002  Rune of Unleashed Fire            0.04       0.02      12024       50832   4.23             1.39              3
1287665  Rune of Lingering (periodic)      0.28       0.13        752        2331   3.10             0.09              0
-- Shaman-Elemental: spread of the plain heals
-- Warrior-Arms: shields on it, absorbed by one application
1287955  Rune of Void-Tainted Shell      0.78       1.16       19374        56652           19448            60397   3.1
log 26218741 (2026-11-22T03:22:52.000Z)
-- Monk-Brewmaster: heals
1263002  Rune of Unleashed Fire            1.29       1.32      12307       36920   3.00             1.22              3
1287908  Rune of Self-Mending              2.34       0.43       6391       19171   3.00             0.44              1
1287665  Rune of Lingering (periodic)      9.19       10.1        769        2308   3.00             0.08              0
-- Monk-Brewmaster: spread of the plain heals
-- Shaman-Restoration: heals
1263002  Rune of Unleashed Fire            7.54       7.98      12330       36990   3.00             1.22              2
1287665  Rune of Lingering (periodic)      48.9       51.4        771        2312   3.00             0.08              0
1287908  Rune of Self-Mending              1.25       0.85       5916       18495   3.13             0.56              1
-- Shaman-Restoration: spread of the plain heals
-- Druid-Feral: heals
1287908  Rune of Self-Mending              0.91       0.65       6634       19926   3.00             0.64              1
1263002  Rune of Unleashed Fire            1.00       0.36      12745       38313   3.01             1.26              3
1287665  Rune of Lingering (periodic)      7.77       2.78        797        2395   3.01             0.08              0
-- Druid-Feral: spread of the plain heals
-- Rogue-Outlaw: heals
1263002  Rune of Unleashed Fire            1.09       0.04      12657       39383   3.11             1.26              3
1287665  Rune of Lingering (periodic)      8.09       0.34        791        2461   3.11             0.08              0
-- Rogue-Outlaw: spread of the plain heals
-- Rogue-Outlaw: shields on it, absorbed by one application
1287955  Rune of Void-Tainted Shell      0.93       1.22       20394        63814           20437            70987   3.4
-- Warrior-Arms: heals
1287908  Rune of Self-Mending        0.95       0.92       6231       19102   3.07             0.59              1.76   
-- Warrior-Arms: spread of the plain heals
log 27700909 (2026-12-20T03:43:57.000Z)
-- Druid-Guardian: heals
1263002  Rune of Unleashed Fire            1.00       0.41      40243       40071   1.00             3.87              3
1287908  Rune of Self-Mending              1.08       0.39      24073       23892   0.99             1.13              1
1287665  Rune of Lingering (periodic)      7.67       3.00       2515        2507   1.00             0.24              0
-- Druid-Guardian: spread of the plain heals
-- Shaman-Restoration: heals
1263002  Rune of Unleashed Fire            7.01       7.90      36890       36877   1.00             3.56              2
1287665  Rune of Lingering (periodic)      46.1       51.0       2306        2303   1.00             0.22              0
-- Shaman-Restoration: spread of the plain heals
-- Shaman-Restoration: shields on it, absorbed by one application
1287955  Rune of Void-Tainted Shell      0.66       1.26       59351        67900           59466            73662   1.2
-- DemonHunter-Havoc: heals
1287908  Rune of Self-Mending              0.62       0.31      19207       18464   0.96             1.76              1
-- DemonHunter-Havoc: spread of the plain heals
-- Rogue-Subtlety: heals
-- Rogue-Subtlety: spread of the plain heals
-- Rogue-Subtlety: shields on it, absorbed by one application
1287955  Rune of Void-Tainted Shell      0.89       1.16       59928        58339           59978            65009   1.0
-- Warrior-Arms: shields on it, absorbed by one application
1287955  Rune of Void-Tainted Shell      0.77       1.18       59916        58504           60015            67148   1.1
log 27915621 (2026-12-24T11:33:09.000Z)
-- Druid-Guardian: heals
1263002  Rune of Unleashed Fire            1.17       0.40      39646       40123   1.01             3.73              2
1287665  Rune of Lingering (periodic)      8.77       2.95       2478        2505   1.01             0.22              0
1287908  Rune of Self-Mending              0.39       0.30      20016       20899   1.04             1.05              1
-- Druid-Guardian: spread of the plain heals
-- Shaman-Restoration: heals
1263002  Rune of Unleashed Fire            7.87       7.62      35475       36929   1.04             3.41              2
1287665  Rune of Lingering (periodic)      48.1       49.5       2218        2305   1.04             0.21              0
1287908  Rune of Self-Mending              1.00       0.81      17734       18348   1.03             1.59              1
-- Shaman-Restoration: spread of the plain heals
-- Priest-Shadow: heals
1287908  Rune of Self-Mending              1.55       0.97      17809       18646   1.05             1.54              1
1263002  Rune of Unleashed Fire            0.08       0.06      37260       37033   0.99             3.58              2
1287665  Rune of Lingering (periodic)      0.62       0.44       2328        2315   0.99             0.22              0
-- Priest-Shadow: spread of the plain heals
-- Rogue-Assassination: heals
1287908  Rune of Self-Mending              0.86       0.59      18591       18615   1.00             1.71              1
-- Rogue-Assassination: spread of the plain heals
-- Warrior-Arms: heals
-- Warrior-Arms: spread of the plain heals
```
