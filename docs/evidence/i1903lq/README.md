# Item 1903: Nalorakk 246404, Forceful Slam, Echoing Maul and the Echo plan

Read from the stored waves of `i1903kq` and `i1903lc` and the seven reference logs, plus one start of one party (+24, `i1903lc/stage/den-meta-key24.stage`) on build d3c1a48dd93. The changes after it (a cast its member
walks out of, the tank's margin in the Echo plan) have unit tests and a boot, no pull.

| problem | measured | correction |
|---|---|---|
| Slam 1297797 on the tank | Brewmaster, killed: with neither brew 18 of 128, Fortifying Brew 0 of 38, Celestial Infusion 1 of 280, both 0 of 127. 127 of 165 Fortifying Brews stood beside Celestial Infusion. Blood, killed or saved by Purgatory: no defensive 31 of 63, Icebound Fortitude 0 of 4, Vampiric Blood 2 of 10. Median health before it: Brewmaster 100 %, Blood 82 % with no defensive. Echoes stopped in the 40 s before: 0 in the three last deaths, 6 in the one before | Fortifying Brew only for a Slam Celestial Infusion is not back for (its row and the controller's order); Blood keeps Vampiric Blood for it, then Icebound Fortitude, and a Death Strike just before |
| Maul 1242887 at 9 s and 34 s | our hits are the logs' size; the logs' members have a defensive on at nearly every one, ours had no order at a projection below 0 (kept for a later window). In the start defensives also went to the Slam, which struck none of those members: the paladin's Divine Shield (first Slam) and Divine Protection (fourth), 21 s before the Maul that killed it | a hit that kills takes a kept defensive; a cast the member still has the time to walk out of is not its hit; `_kits/defend_marked.dsl` |
| Echo plan | `tables/switches.txt`: 135 and 76 wait/clear switches in two waves, 88 and 61 with the member still a taker | crossings count as the taker's; margins on the taker and on waiting |
| a hit Purgatory 114556 absorbs | the stored builds had no Purgatory script, so the core reported the kill with the death state unset; the merged script stops the kill itself | no death reported while the death state is not set |
| soak after the tank's death | only a living party tank could get the order | `BotSoakStandIn` |

The start (`tables/start-events.txt`): the Blood tank took 15 Slams and lived until the party was ended at 7 minutes; the first Maul killed nobody. The four others died, one of them twice (30.6 s to 200.6 s on the table's clock, four of the five at a Maul), so it is no
proof of the Maul correction. The tank never died, so the stand-in has not run. It has 12 switches in 13 member-Furies, no fewer than the stored waves; none is of the kind "same count", and the margin was widened after it.

The Slam table uses assumed aura lengths and compares stored casts, not a trial. Readers: `readers/`.
