# Quests 65939, 66055, 65898, 66117, 65691, 49452 and 86565 (item 2041)

Each wave: solo bots of three classes (frost mage, retribution paladin, beast mastery hunter) per quest and guide source, staged from
`waveN.stage` at the step before the quest. `gear provision dps normal` gives them item level 1 to 3 on seven or eight slots.
`waveN-outcomes.txt` is `outcomes.py` over the wave's event database (accepts, turn-ins, deaths with the killer and the attackers at
once), `waveN-cygenoth.txt` each fight with Cygenoth: the damage the bot did, and per spell `[hits, health lost, absorbed]` (0 = melee).
The databases are listed in `RAW-WINDOWS.md`.

| quest | cause | change |
|---|---|---|
| 65939, 66055 | the spawn pack put the maximum level population (mostly elites) where the campaign's Qalashi stand | two phases that change with 66057; 18 single campaign Qalashi; the guide rows name them |
| 66055 | credit 192998 had no source; one fragment stood 7 yd from an elite; bare guide points led to the citadel's roof | an area at the vaults' entrance; 13 fragment positions, back after 60 s; those guide rows are deleted |
| 65898 | Hypoxicron fought together with the Sundered Runebinder on the way to the locus, or dead when the locus was used | using the locus summons the player's own Hypoxicron |
| 66117 | nothing gave this bonus objective | areas over its polygon give it |
| 65691 | the fight had no spells and one spawn for everyone | `npc_cygenoth`: a personal fight in two parts, helpers, dialogue |
| 49452 | item 158063 had no source | Reclaimed Axe (281909) spawns with its loot; repeated sightings of one creature are pools |
| 86565 | the height probe found a surface over the vortex point; the first point was under a roof edge | both guide points moved |

Cygenoth's two parts are in the client's data: Mind Flay 394167 and Worldbreaker's Wrath 394262 need aura 394166 (Infused with corrupted
magic) on their caster, and Crimson Flame 394275 excludes it. He casts 394166 at 15 % health with the line "Witness the powers he has
gifted me!".

Two bot rules changed beside the data: what an enemy casts in its fight with the bot no longer counts toward the five ground hazards that
end a kill step (`BotQuestMgrCombat.cpp`), and the log sweep leaves an area's quest alone (`BotQuestMgrLog.cpp`): bots whose guide does
not name 66117 abandoned it at every area they entered.

Waves 6 to 8 run the two sources the first five leave out: 49452 on the Zygor guide and 86565 on RestedXP. RestedXP's rows for the Stellar
Vortex have the action `kill` and x 2188.32; the moved point reaches them from wave 8 on.
