# Item 354 gate observation (slice-354gates, Bot.Rotation.Debug=1, party Chana(client DK)+Trailbot(prot)+Levelbot+Morlune(priest, holy)+Darkweaver(druid, restoration), all `.bots strategy voidspark`)
Staging via client chat: `/target X` + `.aura N` (31589 Slow=magic, 3436 Wandering Plague=disease, 702 Curse of Weakness=curse).
DispelType: 1 magic, 2 curse, 3 disease, 4 poison (so "dispel_candidate(3)" is DISEASE, not curse; priest cannot dispel curse).
- Gate 1: magic on Levelbot, disease on Trailbot -> `cast 527 on Levelbot (line 25)`, `cast 440006 on Trailbot (line 27)`. Curse 702 then sat on Levelbot (character_aura guid 9 spell 702) for 4 further disease re-casts with NO 527/440006 on Levelbot (skipped).
- Gate 3 (self_dispellable): Slow on Morlune -> `cast 527 on Morlune`; disease -> `cast 440006 on Morlune`. target_dispellable(9) not distinguishable, not forced.
- Gate 2: INCONCLUSIVE. Druid rung fired once: `Darkweaver rotation spell 20484 REFUSED ... unmapped result (92)` = SPELL_FAILED_NOT_SHAPESHIFT (druid stuck in a form, running ~17 yd/s away from the group). After removing forms, bots self-revive in 4 s (Bot.CorpseRecovery) before Rebirth was chosen; the priest's own Resurrection (2006) also races. The log never names the Rebirth target.
- Gate 4 (two maps) and 5 (BG/arena): not attempted / blocked.
