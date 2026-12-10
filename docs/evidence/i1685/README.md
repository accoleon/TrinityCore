# Hero tree keystones (slice slice-i1685)

| file | what |
|---|---|
| `wing1-presence.stage` | run 41's wing 1 roster (`../i1385/run41-tier-bonuses/wing1-tier.stage`) under the suffix `hk`, `goal none` |
| `presence-traitcheck.txt` | `.bots traitcheck` of all 25 bots (active subtree, entries of the inactive subtree counted apart, active entries not known) and `.bots knows` of each tree's keystone |
| `wcl_hero_trees.py`, `node-subtree.txt`, `subtree-names.txt` -> `wcl-hero-trees.txt` | Warcraft Logs Nek'zali (3470) raid finder: the hero subtree of the first 8 ranked players per spec of the wing 1 roster, from their combatant talent tree node ids |
| `dummy-after.stage` -> `dummy-after.txt` | run 40's Retribution paladin and Arms warrior at the Raider's Training Dummy (spawn 850249), binary with Dawnlight and Slayer's Dominance scripted |
| `dummy-arms-lone.stage` -> `dummy-arms-lone.txt` | the warrior alone at the dummy |

Each named default build's hero subtree (startup `talent_named_build` event) equals the bot's
`CurrentCombatTraitConfigSubTreeID`: Retribution 50 Herald of the Sun, Arms 60 Slayer. Run 40's Light's Guidance 427445 and
Demolish 436358 are the Templar and Colossus keystones: the core grants every hero subtree's keystone entry in the config,
and only the active subtree's entries apply spells. The missing damage was two unscripted keystones: Dawnlight 431377
(all dummy effects) and Slayer's Dominance 444767 (a proc trigger aura with no trigger spell).
