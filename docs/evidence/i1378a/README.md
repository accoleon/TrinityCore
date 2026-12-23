# i1378a: the client data behind one Normal Prey hunt

Source reading only: no server code, SQL or test exists in this set. Everything is from the DB2 files unless marked
"not verified". Readers: `condition_tree.py` (player conditions and modifier trees of quest 91114),
`spell_effects.py` (data element setters, Prey spell names), `spell_dump.py` then `spell_query.py <id|a-b|-g RE lo hi>`.

## Hunt state = character data elements (PlayerDataElementCharacter ids)

The core has `Player::SetDataElementCharacter` / `GetDataElementCharacter`, spell effect 336 sets them, and the
characters database stores them, so they persist across logout with no new table.

| element | meaning | evidence |
|---|---|---|
| 137 | target index 1-34 (quest order, 91095 = 1, Consul Nebulor 91114 = 20) | PlayerCondition 141430-141459, 159203-159206 |
| 140 | difficulty 1 Normal, 2 Hard, 3 Nightmare | PlayerCondition 141425-141427 |
| 141 | zone 1-5 | PlayerCondition 141421-141424, 159515 |
| 143 | progress | widget expressions 49035-49037 |
| 462 | progress needed (the maximum) | same expressions |
| 144 | hunt stage: 0 none, 1 and 2 used by conditions; 1 = hunting, 2 = target revealed is an inference | PlayerCondition 141587-141589, 149335 |
| 148 / 149 / 150 | target / difficulty / zone chosen for a custom hunt | spells 1240592-1240630 |

Account element 188 = difficulty unlocked (1-3), set to 1 by 1271434, the RewardSpell of 93086.
Reset: 1240631 Reset Data (137,141,140,143,144,462,469,470,471 and 1269688). Completion 1244010 does not clear
137/140/141/143, and the table offers a target only while 137, 140 and 141 are 0.

## Crystal widget: no packet of its own

UiWidget 7663 (type 31 PreyHuntProgress, widget set 283, maps 0 / 2694 / 2771) is computed by the client:

| shown | condition |
|---|---|
| widget | aura 1277861 Active Prey Hunt (expression 50645) |
| stage 1 | element 143 < 462 / 3 |
| stage 2 | 462 / 3 <= 143 < 2 * (462 / 3) |
| stage 3 | 143 >= 2 * (462 / 3) |
| stage 4 | aura 1259096 Final Strike |

Reading function 37 (`WSE_FUNCTION_UI_WIDGET_DATA`) as (source type, id), with 82 = character element, 8 = aura, 1 = expression, is an inference from the numbers.
It returns 0 on the server; the server does not need it.

## Hunt Table offers

Each target has one world state: 28970 + (index - 1); Consul Nebulor = 28989. Value = 3 * (zone - 1) + difficulty, so
Normal is 1 / 4 / 7 / 10 for zones 1-4. AdventureMapPOI 228 / 257 / 286 / 315 are 91114 in zones 1-4. Any target can
be offered in any zone, so crystal points are keyed by quest AND zone. Zone 1 = Eversong Woods (map position and the
Zygor point); the names of zones 2-5 are not verified.

PlayerCondition 141147 (91114, zone 1) needs all of:
- world state 28989 = 1, and PrevQuestLogic 65536 on 91114 itself (read as "not completed"; not checked in the core);
- PC 140904: elements 137, 140, 141 = 0; aura 1241863 Prey Scouting Map Validation Aura; not on quest 91277; not
  completed 91415. The aura is the at-the-table check: grant it when the table opens, remove it when it closes;
- PC 144922: quest 90806 "Completed Midnight Main Campaign" completed (character or warband) and account element 188 in 1-3.

A staged hunter therefore also needs 90806 rewarded, and element 188 set (whether staging a quest as rewarded casts
its RewardSpell is not verified).

## Creatures

- Ambusher: 247334 + index - 1, from the thirty "Summon Prey [DNT]" spells 1242919, 1242922-1242950 (SummonProperties 6375).
  Consul Nebulor = 247353 (spell 1242940), HealthModifier 5.
- Final target, Normal: 246510 (Zygor kill step for 91114, HealthModifier 5). 246963 is Zygor's id for Hard and
  Nightmare (modifier 8); 246964 has 12.5. 247181 and 253912 are further copies whose use is unknown.
- Hunted Remnant 246605 / 271689: "Ambush" 1249290-1249319, one per target; Nebulor 1249310 -> 271689 (65 s).
- Traps: creatures 247042, 247053, 247070-247082 (Vignette 7667). Which is Nebulor's is not verified. Credit 248877.
- Minor Coalescing Anguish 257203 (Vignette 7443, shown with difficulty 1-3, element 144 = 1, aura 1241102); its add is
  257205, summoned by 1270995 after 1270993 (2 s cast). Major 252787 / 252788 / 1256776: difficulty 2-3 only.
- Remnant of Anguish: object 555631 (chest; 300 s, from 1242380), object 584775 is the unlock quest's copy.
- Hunt Table 245824 (WidgetSet 1843). Return portal object 630870, spell 1283730.

## Ambush spells

| spell | data |
|---|---|
| 1241102 On the Hunt | permanent aura while hunting |
| 1282933 Ambush Alert | 5 s, triggers the boss emote 1282939 |
| 1241566 Ambush Blocker | 180 s, also removes 1241561; read as the gap between ambushes |
| 1241561 Active Ambush | 70 s |
| 1241591 Fixated Ambush | fixates "until convinced to flee or after" 1259781, which lasts 60 s |
| 1241573 / 1241574 Ambush | maximum health +50% / +100% |
| 1260245 Recovering Strength | the wounded target, distracted |
| 1260432 Riposte | 1 s cast, 10 yd: "Strike at your prey with vengeance, causing them to flee once more" |
| 1242005 Attempting to Disarm Trap | 2 s cast, 20 yd |
| 1241319 On the Hunt | gives credit 246472 |
| 1249760, 1281522 (3 s delay) | Personal Phase - Spawn Boss |
| 1248794 Personal Phase - Aura | aura 261, phase 27237; cleanup 1269688 |
| 1249605, 1272851 | Prey Killed Cleanup; 1272851 is the Normal one |

## Consul Nebulor's abilities: candidates only

No DB2 row links a spell to him, and `creature_template_spell` returned no row for his entries. Name and id proximity
suggest Gravity Well (1255851 or 1285936, 2 s cast) and Null Beam 1255822 or Umbral Beam 1255885. Not verified.

## Unlock chain, world DB

Starters and enders exist for 92926 (246231 -> 253513), 92945 and 93043 (253513 -> 253513), 93086 (253513 -> 246231).
92177 has ender 246231 and no starter. 92945 needs object 602732 and credits 253611 (spell 1259477), 253530 (1259286),
253531 (object 584775), 253532 (object 584756). 93043 needs object 584776 used and creature 253598 killed.

## Amounts with no source

Progress per activity, the maximum (element 462), the ambush chance and the final fight's timers.
