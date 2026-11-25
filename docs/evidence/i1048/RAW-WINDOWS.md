# Raw windows (item 1048)

Archived outside the tree under `stacks/evidence-archive-2026-11-25/docs/evidence/i1048/`:

| file | md5 | what |
|---|---|---|
| Server-boot1.log | f9fb5262363c736c350098538a7234d7 | boot 1 (binary 46a0afef24, 18:02-18:14 UTC): first pulls, no script logger |
| Bots-boot1.log | f76c535d5f1f8adf40f4f20cbb4e60d7 | boot 1 Bots.log (line 2: `loaded 2046 boss event cast rows`) |
| Server-boot2.log | 79946a378bc54e4de9599b7f3ce4360c | boot 2 (binary 46a0afef24, script loggers on, 18:14-18:18): Echoing Maul not predicted (IsPositive skip) |
| Bots-boot2.log | 62acd218db6e5f9c3b435a979d946eaf | boot 2 Bots.log |
| Server-boot3.log | 5c2961b93e7978900a9c18249aae785a | boot 3 (binary 106ec0337c, 18:18 on): line 16105 first `Echoing Maul lands on Natank, area damage 1242887 result 0`; 16183+ Hoardmonger casts |
| Bots-boot3.log | 8e306f9ec67244d28d632a80cfcfa3ee | boot 3 Bots.log (line 2: `loaded 2046 boss event cast rows`) |
| bots-events.sqlite | e106eff27a38a8bce32aab062ab0957f | the slice's bot-events file (all three boots): Combat.timeline.entry, Combat.damage.taken, Combat.heal.learn_cast |

The excerpt files in this set carry the sqlite3 queries that produced them (read against the archived copy, same rows).

Review run (binary 01c845bc80; slice config adds the Server.log timestamp, `Appender.Server` flags 19):

| file | md5 | what |
|---|---|---|
| Server-boot4.log | c11c6bc6473c0f81b6462bceeab3fada | boot 4 (18:28-18:34 UTC): build boot, first Stockade attempt (level-20 party died to the adds) |
| Server-boot5.log | a9c2f9948d833ad2435c8a781e295ea3 | boot 5 (18:34 on, timestamped): Hoardmonger lines 16178-16277, Nalorakk Maul lines 16172-16258 |
| Bots-boot5.log | 5c43a382b7fcfa19baacba9f2ceccbea | boot 5 Bots.log (`loaded 2046 boss event cast rows`) |
| bots-events-boot5.sqlite | a08400c286f86a1dd34839a0e8610152 | the bot-events file at the end of boot 5's pulls (read by hoard_pairs.py and the *-boot5.txt excerpts) |
