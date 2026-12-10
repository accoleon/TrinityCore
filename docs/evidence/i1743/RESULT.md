# item 1743 raid buffs after a wipe (slice i1743, Nek'zali raid finder, 25 bots)

Before (old rotation rows): pull 1 vs pull 2: stamina -4.7% on every player; encounter_aura rows 1126/1459/21562 present for pull 1 (24 each), absent for pull 2.
After (rows recast while any member lacks the aura; pull hold waits for them): pull 7 vs pull 8, columns guid|name|class|stamina7|stamina8|primary7|primary8:
130|Zeithaethx|1|35698|35698|2375|2375
129|Horbroumx|1|41119|41119|2593|2593
125|Lelkraelx|1|25277|25277|1850|1850
109|Hornarbrisx|1|49865|49865|2246|2176
127|Beltranusx|2|31562|31562|2049|2049
124|Shellorrx|2|44539|44539|2513|2513
119|Hizeisx|2|28362|28362|1860|1860
116|Muvlellx|2|28744|28744|1752|1752
114|Nahivlelnx|2|32555|32555|2577|2577
131|Fuselnx|3|31348|31348|2131|2131
128|Horechaexx|3|42139|42139|2393|2393
123|Riahixx|3|40657|40657|2516|2516
122|Flodrarx|3|25580|25580|1661|1661
121|Nouvialelthx|3|40471|40471|2318|2318
117|Brachorhoux|3|27536|27536|1832|1832
113|Dunoubrelx|5|41197|41197|3272|3272
115|Flodimx|6|25364|25364|1874|1874
118|Kriadrarx|8|36658|36658|3030|3030
112|Raereilx|10|30684|30684|2531|2531
132|Thaetharsx|11|24989|24989|2106|2106
111|Kraenellx|11|25616|25616|2084|2084
110|Baehelkx|11|44908|44908|3312|3312
108|Vorgufenx|11|68919|68919|2496|2496
120|Zalamx|12|45321|45321|4208|4208
126|Zelkakorthx|13|42437|42437|3113|3113

encounter_aura (encounter|spell|receivers):
7|1126|46
7|1459|24
7|6673|70
7|21562|24
8|1126|70
8|1459|24
8|6673|47
8|21562|24

Stamina is identical for all 25. Primary stat: 24 of 25 identical or +-0%; Hornarbris (Protection Warrior) strength 2246 -> 2176 (-3.1%) with all four raid buffs present in both pulls (cause not traced).

## Final build (reach bound + recast guard), pulls 10 vs 11 (11 was a kill; no second wipe came after the final build)
Zeithaethx s35698->35698 p2442->2375
Horbroumx s41119->41119 p2593->2593
Lelkraelx s25277->25277 p1850->1850
Hornarbrisx s49865->49865 p2176->2176
Beltranusx s31562->31562 p2049->2049
Shellorrx s44539->44539 p2513->2513
Hizeisx s28362->28362 p1860->1860
Muvlellx s28744->28744 p1752->1752
Nahivlelnx s32555->32555 p2577->2577
Fuselnx s31348->31348 p2131->2131
Horechaexx s42139->42139 p2393->2393
Riahixx s40657->40657 p2516->2516
Flodrarx s25580->25580 p1661->1661
Nouvialelthx s40471->40471 p2318->2318
Brachorhoux s27536->27536 p1832->1832
Dunoubrelx s41197->41197 p3272->3272
Flodimx s25364->25364 p1874->1874
Kriadrarx s36658->36658 p3060->3030
Raereilx s30684->30684 p2531->2531
Thaetharsx s24989->24989 p2106->2106
Kraenellx s25865->25865 p2319->2319
Baehelkx s44908->44908 p3312->3312
Vorgufenx s68919->68919 p2496->2496
Zalamx s45321->45321 p4208->4208
Zelkakorthx s42437->42437 p3113->3113
24 of 25 primary identical; Zeithaethx (Fury Warrior) strength 2442 -> 2375 (-2.7%); stamina identical for all 25.
Range test (range.stage): Pria (Priest) and Warb (Warrior) 100 yd apart in Elwynn, 160 s: Pria 21562 x1, Warb 6673 x1 (cast_verified), no repeat.
