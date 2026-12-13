## Answer

I could not get Wowhead's priority text, so these lists come from SimulationCraft's `midnight` branch for Enhancement, not from Wowhead. The Wowhead rotation page (patch 12.1.7, updated 2026/10/13) returned only its title, and Icy Veins returned a 403.

Two lines in the single target list were cut off in the fetch. They are the `sundering` condition and the first `primordial_storm` condition. Four AoE lines were split across lines in the file and were rejoined from the fetch.

**Totemic single target (one enemy, Surging Totem talented)**
1. Surging Totem, when no adds are due within 30 s or the fight ends within 30 s.
2. Crash Lightning, if Voltaic Blaze is ready and Flame Shock is not ticking.
3. Voltaic Blaze, if Flame Shock is not ticking.
4. Flame Shock, if not ticking.
5. The cooldowns list (trinkets, racials, potion, Power Infusion).
6. Sundering, if Surging Elements is talented, Whirling Earth is up, or Feral Spirit is talented. The rest of the condition was cut off.
7. Lava Lash, if Whirling Fire or Hot Hand is up.
8. Voltaic Blaze, if the Season 2 2-piece set bonus is worn and either Doom Winds is down or Maelstrom Weapon is below 8.
9. Primordial Storm, if Bloodlust is up and Maelstrom Weapon is at least 9.
10. Doom Winds, when no adds are due within 30 s or the fight ends within 10 s.
11. Crash Lightning, if its buff is down or Storm Unleashed is talented. The rest of the condition was cut off.
12. Windstrike, if Thorim's Invocation is talented and Ascendance is up.
13. Ascendance, when the Thorim's Invocation Lightning Bolt condition holds.
14. Primordial Storm, at 10 Maelstrom Weapon stacks or when its buff has under 3.5 s left. The rest of the condition was cut off.
15. Stormstrike, if Thorim's Invocation is talented and Doom Winds is up.
16. Lightning Bolt, if Elemental Tempo is talented, Hot Hand is up and Maelstrom Weapon is at least 9. The rest of the condition was cut off.
17. Lava Lash.
18. Stormstrike.
19. Voltaic Blaze.
20. Crash Lightning.
21. Lightning Bolt at 5 or more Maelstrom Weapon stacks.
22. Flame Shock.

**AoE (more than one enemy)**

The Maelstrom Weapon spender is Chain Lightning at 9 stacks, or 10 with Surging Totem talented. Tempest and Primordial Storm are spent at 10 stacks. The Maelstrom Weapon thresholds shown are for Stormbringer's Tempest and Totemic's Primordial Storm lines. The AoE list covers both builds.
1. Voltaic Blaze, if Surging Totem is talented and Flame Shock has expired.
2. Flame Shock, if not ticking.
3. Surging Totem.
4. Ascendance, when the Thorim's Invocation Chain Lightning condition holds.
5. The cooldowns list.
6. Sundering, if Surging Elements is talented or Whirling Earth is up.
7. Lava Lash, if Whirling Fire is up.
8. Doom Winds.
9. Crash Lightning, if Thorim's Invocation is talented, Whirling Air is up, and Doom Winds or Ascendance is up.
10. Windstrike, if Thorim's Invocation is talented and Whirling Air is up.
11. Stormstrike, if Thorim's Invocation is talented, Doom Winds is up and Whirling Air is up.
12. Lava Lash, if Splitstream is talented and Hot Hand is up.
13. Tempest at 10 or more Maelstrom Weapon stacks, unless both Ascendance and Doom Winds are up.
14. Primordial Storm at 10 or more Maelstrom Weapon stacks.
15. Crash Lightning, if Thorim's Invocation and Splitstream are talented, Hot Hand is up, and Doom Winds or Ascendance is up.
16. Windstrike, if Thorim's Invocation and Splitstream are talented and Hot Hand is up.
17. Stormstrike, if Thorim's Invocation and Splitstream are talented, Doom Winds is up and Hot Hand is up.
18. Chain Lightning at 9 stacks (10 with Surging Totem), if Splitstream is talented and Hot Hand is up.
19. Voltaic Blaze, if Fire Nova is talented or the Season 2 2-piece set bonus is worn.
20. Crash Lightning.
21. Windstrike, if Thorim's Invocation is talented.
22. Stormstrike, if Thorim's Invocation is talented and Doom Winds is up.
23. Chain Lightning at 9 stacks (10 with Surging Totem).
24. Sundering, if Feral Spirit is talented.
25. Voltaic Blaze.
26. Lava Lash, if the Searing Totem pet is active.
27. Windstrike.
28. Stormstrike, if charges are at least 1.8 or Converging Storms is at max stacks.
29. Sundering, if Surging Totem has more than 25 s of cooldown left.
30. Stormstrike, if Surging Totem is not talented.
31. Lava Lash.
32. Stormstrike.
33. Chain Lightning at 5 or more Maelstrom Weapon stacks.
34. Flame Shock.

## Findings
- Routing: `single_totemic` runs when there is 1 enemy and Surging Totem is talented. `aoe` runs when there is more than 1 enemy. Source: https://raw.githubusercontent.com/simulationcraft/simc/midnight/ActionPriorityLists/default/shaman_enhancement.simc
- The single target list above is that file's `actions.single_totemic`, in file order.
- The AoE list above is that file's `actions.aoe`, in file order. It has no separate Totemic AoE list.
- A summary of the same file says the Stormbringer single target list leads with Primordial Storm at high stacks, then Stormstrike, Voltaic Blaze, Sundering and Lava Lash. Same source.
- The Wowhead guide "Enhancement Shaman Rotation Guide - Midnight" is patch 12.1.7, updated 2026/10/13. https://www.wowhead.com/guide/classes/shaman/enhancement/rotation-cooldowns-pve-dps
- Icy Veins and Method's pages are hit by an older or conflicting snapshot: Icy Veins' Midnight guides call Totemic the stronger single target build on a 1-minute burst timer, while a later Icy Veins page says Stormbringer leads in all scenarios in Season 2. Method's Stormbringer order is Voltaic Blaze, Crash Lightning, Stormstrike during Doom Winds, Tempest at 10, Lightning Bolt at 10, Stormstrike, Lava Lash. https://www.icy-veins.com/enhancement-shaman-wow-pve-dps-guide and https://method.gg/guides/enhancement-shaman/playstyle-and-rotation
- I did not search this repo, `trinitycore/` or `third-party-cores/`, and did not check DB2 for the spell data. A Bash permission denial blocked the local search.

## Open questions
- What Wowhead's own 12.1.7 priority text says, and whether it matches SimulationCraft's lists.
- The cut-off conditions on single target lines 6, 11, 14 and 16, and the cooldowns list contents.
- Which build leads in the current season, given the conflicting Icy Veins pages.
- What the `ti_lightning_bolt` and `ti_chain_lightning` conditions expand to.
- Whether the Maelstrom Weapon thresholds (5, 9, 10) hold on the live 12.x client.

Sources: [SimulationCraft Enhancement list](https://raw.githubusercontent.com/simulationcraft/simc/midnight/ActionPriorityLists/default/shaman_enhancement.simc), [Wowhead guide](https://www.wowhead.com/guide/classes/shaman/enhancement/rotation-cooldowns-pve-dps), [Icy Veins](https://www.icy-veins.com/enhancement-shaman-wow-pve-dps-guide), [Method](https://method.gg/guides/enhancement-shaman/playstyle-and-rotation)
