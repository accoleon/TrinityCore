# Raw windows (archived, not in the tree)

Archive root: `stacks/evidence-archive-2026-12-08/docs/evidence/i1385/run12-health/`

| file | md5 | what |
|---|---|---|
| Server.attempt1.log | 52cd78f2b8efd67f6d02eec4ed444a3e | code 9cc126a9ba: pulls 1 (The Coiled Altar kill 408.2 s) and 2 (Ula'tek kill 553.6 s) |
| bots-events.attempt1.sqlite | 1eff127860cae35a2d221f331c0ae1e7 | `sqlite3 -readonly ... .backup` after attempt 1 (pulls 1-2) |
| Server.attempt2.log | eacc822c32ed62cb87ae1241de403237 | the attempt 2 boot (same code): pulls 3 (The Coiled Altar kill 402.0 s), 4 (Ula'tek wipe 436.6 s), 5 (Ula'tek kill 642.3 s) |
| bots-events.attempt2.sqlite | 4168a1ad0ff680aa58c06d1bee9ef542 | the same after attempt 2 (pulls 1-5) |

Staging deviations: run 11's set (run11-class). This clone's pool created Benes (paladin), Gregory (hunter), Maddox
(rogue) at guids 91-93 in place of run 11's Benes, Shal, Raiford: the staging files here carry the renamed lines, and
`.bots spec Gregory 254` (Marksmanship, Shal's spec in run 11) is added to level-spec.lines. The slice DB template
held the roster below level 90 and stopped on guide steps: nine bots and then Joel and Elrond needed `bots resume`
before `./stack.sh party` staged the 26 online; Phillip (the level-89 control) got `bots goal Phillip none` and the
25 others `bots goal <name> raiding` (goal.out). Korban was offline when level-spec ran and got `bots spec Korban 256`
afterwards, as in run 11. 115 `.bots give` lines failed on the first pass (109 inventory result 40, the bots were
questing in combat); gear-retry.lines is exactly the failed set, retried after the staging.sql / restage.sql boot;
the slot-16 lines that stay refused (inventory result 13 / 20) are the same off-hands run 11 left unequipped. Maddox
got the run 11 Outlaw list (gear-maddox.lines; 8 refused with result 40 while the raid finder group formed, all
equipped on gear-maddox.retry.lines). `./stack.sh up` after staging.sql recreated the worldserver container from
the image binary (a newer bots build that aborted on `Unknown column 'gear_pinned'`, five restarts, no bot login);
`./dev-loop.sh --stack i1385p --force` redeployed the slice binary before attempt 1.
