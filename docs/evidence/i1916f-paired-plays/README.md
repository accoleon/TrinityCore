# Quests and quest experience with and without the database thread (i1916f-paired-plays)

Base `1fcb03fa0b15` (`slice/i1916fb`), candidate `5e929c241826` (`slice/i1916f`: `BotDb` and one `cast_verified` row per ordered
cast). r0 is the first pair of plays (`docs/evidence/i1916d-db-waits/`, base `9e8e54bc3c0f`, candidate `ab374304cb8b`: other
builds of the same change). r1 and r2 are ten-minute plays, both builds side by side, each from the same database snapshot
(`mysql.start`, a reflink copy taken before the first boot and restored before each round). `play.stage` is the first plays'
stage without the six stop-only bots: 72 open-world questers and seven parties. `Bot.AI.IntervalMs = 25`,
`Bot.Perf.Enable = 1`, `Bot.AutoLogin.Max = 20`, `MapUpdate.Threads = 8`, `Load.Locales = 0`. Host load 47 to 69, both sides alike.

## The 72 open-world questers (base / candidate; chance by group of bots sharing a spot)

| play | quests | quest experience | levels | deaths |
|---|---|---|---|---|
| r0 | 305 / 277 (0.06) | 403,860 / 265,995 (0.06) | 95 / 95 | 23 / 28 |
| r1 | 279 / 287 (0.70) | 352,490 / 412,640 (0.69) | 96 / 99 | 33 / 29 |
| r2 | 288 / 278 (0.55) | 318,715 / 314,825 (0.78) | 98 / 96 | 30 / 35 |
| r1+r2 | 567 / 565 (0.97) | 671,205 / 727,465 (0.71) | 194 / 195 | 63 / 64 |
| all | 872 / 842 (0.45) | 1,075,065 / 993,460 (0.70) | 289 / 290 | 86 / 92 |

The first difference does not repeat: not shown.

## What a Highgora bot without the experience did (`tables/problems.txt`, `tables/harandar.txt`)

- Eversong (`Highgoraa*`) and Westfall (`Highgorad*`): the bot's quest step fails with `objective_no_credit` (86739, 26209;
  87395 once a side), the bot is held (`Pool.hold.kept step_relog`) and does no more guide work. Base 15 such bots over the three
  plays, candidate 10. In Westfall the failure is also the only difference between a bot with four turn-ins and one with none.
- Harandar (`Highgorab*`, guide step 43, quest 90616): the bots die to the rare creatures there (Malgar the Uprooter, Kragthar,
  Binli). Base 32 deaths, candidate 48; step 43 unfinished in the ten minutes for 2 of 12 base bot plays, 6 of 12 candidate.
  Group quest experience is lower for the candidate in all three plays (157,400/97,600, 133,750/78,700, 111,750/39,350).
  Deaths per 100 s at step 43 by play: base 0.41, 0.88, 0.67; candidate 0.94, 0.73, 0.73. The four bots share one fight, this
  group was picked after seeing the result, and three same-signed plays have a chance of 0.25: undecided for this group alone.

## Login (`tables/login.txt`)

All 24 `Highgora*` bots open the same guide and guide step in all six plays. Route history is logged at most 1.1 s after
`Pool.login.entered` on the candidate (0.7 s base), the first step at most 1.1 s (0.8 s base). Median seconds to the first quest
action of the `Highgora*` bots: base 55, 55, 51; candidate 60, 52, 66, set by walking and fighting (login falls in the staging,
some 20 s before the window). No late route start, other route or wait for a login read was seen.
