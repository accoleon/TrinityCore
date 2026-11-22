# i1118 - Holy Paladin mana and Infusion of Light fidelity (item 1118)

Slice `slice-i1118`, Maisara Caverns (map 2874, Normal), level 90. Three parties, each in its own instance copy:
Qtanka/Qtankb/Qtankc (Protection Warrior 73), Qholya/Qholyb/Qholyc (Holy Paladin 65, a fresh `bots create`; the bot
build knows Divine Revelations 387808, Inflorescence of the Sunwell 392907, Avenging Wrath 31884, Hammer of Wrath
1241288), Qmagea/Qmageb/Qmagec (Frost Mage 64). `create.sh` (create, `bots mode staged` so the pool's Max does not log
them out, login), `character level <name> 90`, `bots spec <name> protection|holy|frost`, `party.sh`, `gear90.sh` (item
1073's sets), then `pull.sh <label> 2874 -878.1 393.8 156.8 248684 3` per pull (3 Frenzied Berserkers per tank, tank
hurt 3%/s for 25 s). `Bot.Rotation.Debug = 1`. p-1/p-2 at item 1073's (-945, 430, 155) put two healers out of line of
sight on another floor; p-3 at the new spot pulled neighbouring packs; p-4..p-6 are the clean pulls.

Maisara Normal is gated by PlayerCondition 142014 (WorldState 29798); a TEMP world migration set it to 1 for the run
and is reverted on the branch (as item 1073's run had it).

- `acceptance.check`: `observe slice-i1118 check --since-boot acceptance.check` (the DEBUGTEMP1118 lines, the migrations, the rows).
- `temp-lines.txt`: per pull and healer (temp_lines.py): 387812 grants and the consuming cast before each, 356717,
  Infusion of Light consumers, Holy Light with the buff up, Holy Power from 54149, Shield of the Righteous casts vs
  1270617 grants, Holy Shock recharge before/after each Shield, Avenging Wrath casts, lowest mana.
- `busy.txt`: busy share per pull (item 1073's busy.py).
- `65_holy.dsl`: the compiled rotation source (`sql/updates/characters/master/2026_11_21_01_characters_bot_rotation_i1118.sql`).
