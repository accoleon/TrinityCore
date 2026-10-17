# Item 639 - Word of Glory 315921 (run 2)
Code: `spell_pal_word_of_glory` (spell_paladin.cpp) + migration `2026_10_17_06_world_pal_word_of_glory.sql` (run 1; re-homed from 02 at promote - 03..05 were applied on live first).
Run 2 added console staging verbs in `BotCommands.cpp` (`HandleBotsCastCommand`, `HandleBotsSetCommand`):
- `.bots cast <bot> <spell> [self|<name>] [<hpPct>]` non-triggered cast. With the trailing hpPct it stages in the same
  handler (a questing bot moves hp/mana/HP between console lines otherwise): caster hp%, full mana, 3 Holy Power, strips
  Avenging Wrath 384376/31884 (adds healing), interrupts casts, resets cooldowns/GCD, and `UpdatePosition`s a non-self target
  next to the caster (NearTeleportTo is async -> result 71 LOS). Prints before/after hp, mana, Holy Power and the aura list.
- `.bots set <bot> hp <pct> | power <type> <v> | unaura <id>`; result 91 = NOT_READY (GCD / Holy Power spent by the rotation).
## Results (console.txt, spellhit.txt)
| case | before -> after | heal | ratio |
|---|---|---|---|
| 1 self 100% | mana 250000 -> 250000, HP 3 -> 0 | 29847 | 1.00 |
| 2a self 50% | mana 250000 -> 250000, HP 3 -> 0 | 75517 | 2.53 (exp 2.5) |
| 2b self 10% | mana 250000 -> 250000, HP 3 -> 0 | 108850 | 3.65 (exp 3.7) |
| 3 other bot (Trailbot) | mana 250000 -> 200000, HP 3 -> 0 | 29425 | ~base, no bonus |
| 4 unaura 315921, self 50% | mana 250000 -> 200000, HP 3 -> 0 | 33422 | ~base (1.12, see below) |
Unexplained: the naked base varies 28.9k-33.4k between casts with identical staging (run 1's 83036 heal also). Avenging Wrath
was one source (stripped now); the remaining ~12% is some other transient aura on Andra (not the script: case 4 has no bonus).
Not tuned. Left: identify that aura if exact base matters. Andra's `wogtest` strategy row deleted, strategy back to auto.
