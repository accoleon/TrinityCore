# Racial abilities of the staged races

## Spells and passives against DB2 and the +24 logs

| spell | finding |
|---|---|
| Stoneform 20594 | five dispel effects (poison, disease, curse, magic, bleed), 120 s, category 30 s, no global cooldown, stopped by a pacify and not by a silence; buff 65116 takes 10 % off physical damage for 8 s. Usable with nothing to remove (10 of 71 logged uses). No server change |
| Shadowmeld 58984 | corrected: ends a hostile channel on the user and casts aimed at it; in a dungeon the threat comes back when it breaks. The channel is in the logs; the aimed cast rests on DB2's Force Deselect and the threat on DB2's tooltip |
| Rake 155722 | corrected: the stealth bonus of 60 % also raises the bleed (logs) |
| Touch of Elune 154748 | was an unscripted dummy: now Haste 18:00-06:00, critical strike 06:00-18:00. The two hours are an assumption |
| Gift of the Naaru 370626, 416250 | Rogue and Warlock had no script and healed 0: bound |
| Might of the Mountain, Quickness, resistances, Human Spirit, Hardiness, Command, Heroic Presence, Expansive Mind, Nimble Fingers | DB2 values through generic aura handlers. Read in data and code, not measured in game |

## What the logged uses gave (22 Shadowmelds)

- Feral, 11 of 11: Rake 0.25 to 0.70 s later. Row in `103_feral.dsl`.
- Arms, three: the channel Feast of Misery 1238687 leaves the warrior, the others take 4 or 5 more ticks. Row in `racials.dsl`.
- Havoc, one: a creature's swings go back to the tank. Row in `racials.dsl`, on this single use.
- Guardian, four: drops combat after running ahead. A route step, not a rotation row.
- Arms, three: no traced gain, no row.
- Blood Fury: only Restoration Shamans use it. Gift of the Naaru: no use in any +24 log read, its row has no log behind it.

## Staged check

`racials.stage`, `poison.stage`; auras given with `.bots aura <bot> <spell> add <creature entry>`. Rows: `stoneform-events.txt`,
`shadowmeld-events.txt`.

| type | aura | removed by the bearer's Stoneform |
|---|---|---|
| bleed | Razor Dive 1238439, cast by a creature in the pull | 205 ms after it landed, loss 32 % |
| magic | Glacial Torment 1235549 on two dwarfs | the healer's Purify went to the tank, whose Stoneform was recovering; the healer took its own off with Stoneform in 201 ms, loss 70 % |
| poison | Toxic Spores 1234846 on lightly geared dwarfs | 219 ms, loss 108 %; the second bearer 7.9 s, its Ice Block pacified it |
| curse | Insatiable Hunger 1238801, cast by a creature | at two or more stacks (30 % maximum health) |

- A GM-applied Razor Dive on the tank ran its 10 s: its remaining loss is under the 20 % an own cure needs.
- Auras applied by a creature of a neutral faction read a loss of 0 and get no own cure: the caster must be hostile.
- Shadowmeld, Arms: pressed 0.1 s into Feast of Misery; the warrior took no tick of 1238725, three others five each.
- Shadowmeld, Feral: **no use was followed by Rake at once.** Two came from the shared rows and one had its target die 47 ms later. The
  shared rows now leave the Feral out, its own row asks for a target at half health or more, and a pacified dwarf gets no order. These
  three changes are built, parsed and booted, not seen in a fight.

## Tests and boot

- `[botdispel],[BotRotationDsl],[botdefensive],[BotResourceOrders],[botbattleres]`: `All tests passed (467 assertions in 52 test cases)`.
- The last boot has no `Debug.startup.rotation_rows` refusal; `2026_12_24_30_world_racial_spell_scripts.sql` is applied.

## Events for the party run

- `Group.controller.order`, `kind` dispel, `spell` 20594, `state` landed, `tier` 2, with `aura` and `dispel_type`; `Combat.dispel.cast` with
  `result` removed names each aura taken off.
- `Combat.cooldown.cast`, `spell` 58984: for a Feral `Combat.damage.done` of 1822 follows within 0.7 s.
