# dh877 - Demon Hunter start fast-forward

Slice `slice-i877`, binary `3bddec5cdb37`. Three fresh bots created by `bots create`, goal questing,
mode staged, then left alone (no GM command after creation):
Ffalli (guid 45, Night Elf Demon Hunter), Ffhorde (guid 46, Blood Elf Demon Hunter), Ffevoker (guid 47, Dracthyr Evoker).
Check file: `dh877.check` (`observe slice-i877 check --since-boot`): 14 passed, 1 failed (line 13).

## Config shape
`Bot.StartFastForward.Starts = "Evoker DemonHunter"`; each start has `.Maps`, `.Quests`, `.WaitSeconds`.
DemonHunter covers 1481 and 1468 with one list; WaitSeconds 0 (no intro gives 40077; Kayn 93011 gives it by talk),
Evoker keeps 60. Team positions and the homebind move are shared. Live-conf diff: `bots.conf.StartFastForward.diff`.

## Results
- Ffalli: `rewarded 42/49 quest(s), skipped 7 (level 8 -> 13, xp 10050)`; skipped (race, AllowableRaces):
  39694 40256 39690 40976 40982 40983 41002. Map 0, homebind 0.
- Ffhorde: `rewarded 42/49 quest(s), skipped 7 (level 8 -> 13, xp 7750)`; skipped (race, AllowableRaces):
  39688 40255 39689 39691 44471 44463 44473. Map 1, homebind 1.
- Ffevoker: `rewarded 30/30 quest(s), skipped 0 (level 10 -> 13, xp 5440)` - the same 30/30 as
  `docs/evidence/dracthyr519/NOTES.md:29`.
- No `cannot be rewarded` line; no ERROR line naming a listed quest.
- The same-team variants with no ExclusiveGroup in the DB are all rewarded (40253+38723, 40254+39683,
  39688+40255 / 39694+40256, 44663+44184, 39516+39515): the server's checks do not tell them apart.
- Quest reward spells move the bot after the fast-forward teleport: 39690 casts 192758 Teleport to
  Orgrimmar (lands in Orgrimmar), and a Mardum reward sends the Alliance bot to the Vault of the Wardens
  (spell 205395); the DemonHunter entry for 1468 catches it there (`map 1468 ... rewarded 0/49, skipped 7`)
  and teleports it to Stormwind.

## Guide selection (UTC, bots-events.sqlite)
- Ffalli: login 18:14:02, selects Tiragarde Sound (10-70) 18:14:22, accepts 46727 from NPC 49748 in Stormwind 18:14:28.
  Later stopped at step 5 (46727 `objective_no_credit`: its MONSTER objective has no spawn) - outside this item.
- Ffhorde: login 18:14:02, selects Zuldazar (10-70) 18:14:22, no accept by 18:29:02. Step 1 accepts 51443
  from giver 121210, whose only spawn is on map 1642 (Zuldazar); `creature_queststarter` has no Orgrimmar
  starter for 51443. Stopped 18:20:37 `step_timeout` (giver 121210 not in range).
- Ffevoker: login 18:14:07, selects Tiragarde Sound 18:14:27, accepts 46727 18:14:33.
