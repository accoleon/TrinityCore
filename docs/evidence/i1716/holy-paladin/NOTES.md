Holy Paladin healing against the YrXcwT3CxzbGtPQg#1 reference players (raid finder Nek'zali the Soulcoiler, 3470; band 156.1-195.2 s).

Staging: p.stage = docs/evidence/i1716/remeasure4/p.stage (the Yr#1 roster with its flask lines), staged as concurrent
copies with `./stack.sh stage i1716hp <p.stage> --suffix X`, Bot.Stage.SkipFinderItemLevel = 1 and Bot.Raid.Enabled = 1
in the slice's bots.conf. Every copy: 211 lines, 211 ok, 0 failed. Pulls of earlier copies that re-queued after their kill
(21-24 players, or a 25-player re-queue such as encounter 34) are excluded.

Files: <side>-enc<N>-ref-players.{txt,json} = `telemetry i1716hp encounter N --ref --players [--json]`; summarize.py
(run here) prints per pull the kill time, band, the raid's damage done / healing / damage taken against the reference,
and each Holy Paladin's healing, overheal and damage against its own reference player.

Sides:
- before (c74d0eae73, the slice base): encounters 1, 2, 3 (suffix a, b, c).
- after1 (b151cc99d3, IsPartyHealer by specialization for a stage-seated off-role bot): encounters 9, 10, 11 (d, e, f).
- after2 (c9b0ff4e32, + raid spenders by hero tree + Beacon of the Savior absorb on transfer): encounters 20, 21, 22 (g, h, i).
- after3 (final, tree 5d77e3a3b3: the c9b0ff4e32 binary with migration 2026_12_14_01 recompiled, hash 4331B4B5A5EA3EA14155E17D6708D16BCB3A5802): encounters 31 (k),
  32 (j), 33 (l), 42 (n), 43 (m), 44 (o). In band: 31 (184.8 s, 19 targets), 42 (168.9 s, 17 targets), 44 (157.8 s,
  10 targets); 32, 33, 43 killed under the band with 10-17 targets (target choice, item 1777).

Final build, in band (healing vs own reference player):
  encounter 31: Getelsith 28.1 / 38.7 = 0.73, Vlishougels 25.0 / 21.4 = 1.17
  encounter 42: Getelsith 27.5 / 38.7 = 0.71, Vlishougels 24.6 / 21.4 = 1.15
  encounter 44: Getelsith 17.2 / 38.7 = 0.45, Vlishougels 13.3 / 21.4 = 0.62 (10 targets: raid damage taken 0.69 of the
    reference by telemetry's DTPS row, the healer-seated healers 0.79, the two Holy Paladins together 0.51)
Before, in band: encounter 1 Getelsith 0.37, Vlishougels 1.36; encounter 3 Getelsith 0.32, Vlishougels 1.14.

Cause 1 (the big one): both Holy Paladins are seated as damage by the stage (`finder_role dps`: raid finder seats 5
healers and the Yr#1 log has 7). BotLfgMgr::ApplyQueuedRoleSpec keeps a stage-seated bot's spec and rotation ("plays its
own spec in the seat it queued for, as a player who queues off-role does"), but BotRotationMgr::IsPartyHealer answered
from the seat, so the `party_member` target (BotRotationMgrTick.cpp, TargetKind::PartyMember) resolved nothing: every
single-target heal row (Eternal Flame, Word of Glory, Holy Shock heal, Flash of Light, Holy Light) was dead. Before:
Getelsith 0 Eternal Flame and 0 Holy Shock heals (36-37 Holy Shock casts, all damage), only Light of Dawn
(`first(party_members ...)`/no target) healed. The two reference players heal as healers (38.7 and 21.4 k/s healing).

Cause 2: in a raid every Holy Power spender went to Light of Dawn (its row was first, 3 members below 95 percent within
15 yd is always true in a 25-player raid). Guides (Method, Icy Veins, research findings
$RUNTIME_ROOT/research/20261214T094546Z-holy-paladin-midnight-12-x-raid-healing/findings.md): Eternal Flame is the default
spender under Herald of the Sun, Light of Dawn when many are hurt, Shield of the Righteous when nobody needs healing;
Lightsmith trades healing for damage. Retail raid finder Holy Paladins, ten ranked Nek'zali kills
(`wcl-ref casts 3470 --difficulty raid-finder --ability 85222,415091,156322,85673,20473,19750,82326 --kills 10`):
Holy Shock 10.62/min, Shield of the Righteous 6.70 (5 players), Eternal Flame 3.82 (7), Flash of Light 2.97, Light of Dawn
2.49 (6), Holy Light 0.81. The reference players: Paladin-Holy 1 (Lightsmith) Shield of the Righteous 13, Light of Dawn 2,
no Word of Glory, Holy Shock 32 all damage; Paladin-Holy 2 (Herald of the Sun) Eternal Flame 10, Light of Dawn 3, no
Shield of the Righteous.

Cause 3: Beacon of the Savior 1245368's absorb was granted only on its 8 s tick; DB2 says "Every 8 sec or when Beacon of
the Savior transfers to a new injured target". After the fix the 1245369 absorb rose from 1.2-1.35 k/s to 1.4-3.0 k/s
(Getelsith) and 1.4-1.7 to 2.2-3.2 k/s (Vlishougels; its reference 3.17 k/s).

Stall found in after2 (not shipped): the raid Lightsmith Shield of the Righteous row matched while the boss encounter
holds a party healer in the healer band (BotAI::IsMeleeHealer), out of melee: Vlishougels active 29-57 s of 155-162 s,
Judgment 4 casts, healing 0.33-0.63. Every Shield of the Righteous row now asks victim_distance <= 5.

Demand (after3 encounter 31, in band): raid damage taken 0.91 of the reference counting absorbed damage (summarize.py),
0.77 by telemetry's DTPS row (324.8 of 421.1 k/s), raid healing 0.81 (339.2 of 419.8 k/s); the five healer-seated healers 0.82 of their reference sum (222.6 vs 270.0
k/s), the two Holy Paladins together 0.88 (53.1 vs 60.1). Getelsith's Eternal Flame: 23 casts, 1.32 M effective, 3.22 M
overheal (71 percent), raw 197 k per cast against the reference's 108 k effective per cast. The remaining Getelsith gap
is overheal on a raid that takes less damage than the reference's and has seven healers on it, not missing casts:
Getelsith's share of the raid's healing is 8.3 percent (encounter 31) and 8.1 (encounter 42) against the reference
player's 9.2 percent (38.7 of 419.8 k/s), 0.88-0.90 of it.

Light of Dawn target cap (DB2 5): hits per cast 40/8, 73/15, 60/12, 35/7 in the before and after1 pulls: the cap holds.

Open: Judgment healing 275773 (Paladin-Holy 1: 5.8 k/s, 908 k) has no source in our build (DB2 275773 has one damage
effect; Icy Veins names Lightsmith's Hammer and Anvil on Judgment critical strikes); Pillar of Lights 1232617 (2.35 k/s)
and Hammer and Anvil 433722 (1.97 k/s) are missing for the Lightsmith player; Glistening Radiance 1241866 (3.5 k/s for
Paladin-Holy 2) has no script and its DB2 absorb has no base points; Beacon of the Savior's "follows the target of your
Holy Light and Flash of Light" part is not scripted. A boss encounter holds a Holy Paladin in the healer band while the
Lightsmith reference player stands in melee (Consecration 434 k damage, 13 Shield of the Righteous).
