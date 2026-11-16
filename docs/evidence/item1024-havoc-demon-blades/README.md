# Item 1024: Havoc Demon's Bite gated on Demon Blades
Migration `2026_11_16_02_characters_bot_rotation_havoc_demon_blades.sql` (compiled rows, unchanged).
Staging: `fights.sh` (item 954's Webwood Spider 1986 spawns; Elrond guid 45, `bots goal none`, `character level 35`,
`bots spec havoc`), then `character level 24` for the regression. The counts are `count.py 0 <level>` over
bots-events.sqlite (`Combat.rotation.cast`, `Combat.rotation.cast_refused`, `Combat.metrics.spellhit`).
Results: level35.out, level24.out, unverified.out.
