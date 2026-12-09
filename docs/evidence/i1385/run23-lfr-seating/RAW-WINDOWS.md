# Run 23 raw windows (raid finder seating, spec and talents)

Slice i1385af, branch slice/i1385af. Five fresh rosters (wing1-fa..fe.stage: run 18's wing1-qa/qb.stage under new
suffixes) queued for raid finder wing 3316 (The Soulcoilers) with Bot.Raid.Enabled = 1,
Bot.Raid.PartiesPerWing = 2, then 4, then 5. The raw files are archived, not committed:

Archive: /home/accoleon/wowmidnight-runtime/stacks/evidence-archive-2026-12-09/docs/evidence/i1385/run23-lfr-seating/

| file | md5 | what |
|---|---|---|
| bots-events.sqlite | 22bd9db0dfc3f57b7ec99382f0aa1346 | Group.finder.queue rows (result=queued with spec, spec_name, in_spec), Combat.spec talent/spec_set rows, encounter tables |
| Bots.log | 2b4f4029c5d2ce0b864a303e351b4713 | bot log per boot; Stage lines |
| Bots.log.2026-12-09_18-22-34 | c793a0b5e33ec570cca3326ef779fe96 | bot log per boot; Stage lines |
| Bots.log.2026-12-09_18-28-33 | 5b5e5980c3300d14279c3d16c4139897 | bot log per boot; Stage lines |
| Bots.log.2026-12-09_18-29-18 | 405b1187f942ba8d1c2a13ab7ce005a4 | bot log per boot; Stage lines |
| Bots.log.2026-12-09_18-29-21 | 3336d197fb8ff9f5d2bb7b8066223ad8 | bot log per boot; Stage lines |
| Bots.log.2026-12-09_19-03-29 | 139c169de2131e89c4863d2314ce689e | bot log per boot; Stage lines |
| Bots.log.2026-12-09_19-03-58 | 76b4da37129ab402b5cff5c152cff235 | bot log per boot; Stage lines |
| Server.log | e25be1b907996fc6cc3d4286aeadd2c4 | worldserver log per boot; SMSG_LFG_UPDATE_STATUS updatetype 13 = each raid finder join and its role |
| Server.log.2026-12-09_18-22-34 | 168b20eaac493f500b81005f4d3bfdf8 | worldserver log per boot; SMSG_LFG_UPDATE_STATUS updatetype 13 = each raid finder join and its role |
| Server.log.2026-12-09_18-28-33 | 902f950c73581fc6fa962786cb2e9305 | worldserver log per boot; SMSG_LFG_UPDATE_STATUS updatetype 13 = each raid finder join and its role |
| Server.log.2026-12-09_18-29-18 | 690166d481794a6c997cd085b59ba56f | worldserver log per boot; SMSG_LFG_UPDATE_STATUS updatetype 13 = each raid finder join and its role |
| Server.log.2026-12-09_18-29-21 | 17f38b88bc3d34448c957d513a3a5006 | worldserver log per boot; SMSG_LFG_UPDATE_STATUS updatetype 13 = each raid finder join and its role |
| Server.log.2026-12-09_19-03-29 | cbf5e92a8f11e5ca5e28adf99ef1a31a | worldserver log per boot; SMSG_LFG_UPDATE_STATUS updatetype 13 = each raid finder join and its role |
| Server.log.2026-12-09_19-03-58 | b1d67a2c121aac9d80559c47826f88b6 | worldserver log per boot; SMSG_LFG_UPDATE_STATUS updatetype 13 = each raid finder join and its role |

The committed tables are derived from bots-events.sqlite by seating.py (each `queued` row's spec and role against the
stage file's spec) and from `bots knows` console replies (talent_sample.py, talents-knows-fe.txt).
The before table (seating-before-i1385ac.txt) reads the archived
evidence-archive-2026-12-09/docs/evidence/i1385/run20-nekzali-mechanics/attempt1-Server.log
(md5 c17711a2aaf93ee492c02e4794790d5f).
