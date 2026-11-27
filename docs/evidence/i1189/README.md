# Item 1189: Mistweaver Monk 270 levels 71-90 (Conduit of the Celestials + Spiritfont)

Staging: `create.sh` (45 bots: 9 Protection Warrior 73, 9 Mistweaver 270, 27 Frost Mage 64, level 90), `gear.sh` (item level 219;
the Mistweaver gets the three level-219 leather intellect pieces ItemSparse holds plus neck / ring / cloak / one-hand mace),
`./stack.sh party slice-i1189 <45 names>`, slice bots.conf `Bot.AutoLogin.Min 0`, `Bot.AutoLogin.Max 45`, `Bot.Dungeon.DungeonId 3051`,
`Bot.Dungeon.PartiesPerDungeon 9`, `Bot.Dungeon.QueueWithoutPlayer 1`: nine finder parties in Den of Nalorakk Normal at once.

Organic (finder parties playing the guide): Heart of the Jade Serpent / Yu'lon's Avatar / Flowing Wisdom, Courage of the White Tiger
(chance and 460127 after Invoke Chi-Ji), Strength of the Black Ox / Stampede of the Ancients, Inner Compass, Chi-Ji's Swiftness, Xuen's
Guidance, Spiritfont 1260511 / 1260680 / 1260677 (Soothing Mists, jumps, Chi Cocoons), Yu'lon's Knowledge.

Staged on the same in-dungeon parties: Celestial Conduit (and with it Path of the Falling Star, Jade Sanctuary, Unity Within). Its row
needs 3 members at or below 80 percent in combat, which trash did not produce: `.bots hurt <mage> 2.5-5 10-24` on the 27 mages (party
damage only); the healer's rotation then cast 443028 itself.

DB2 values against the live ones: 443087 EFFECT_1 100 -> 200 (Mistweaver Monk 1258138 EFFECT_22 +100 on label 3429); 1260677 EFFECT_1
10 -> 20 (30 while 1260670 is up, its +50% on label 5729); 1260681 EFFECT_1 36 -> 24.

Window 3 (build fa180a9fb9, no staging): Celestial Conduit, Path of the Falling Star, Jade Sanctuary and Unity Within came from the
rotation (row at 3 members at or below 90 percent, conduit-threshold.txt); acceptance.check 41 passed, 0 failed.
