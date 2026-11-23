# i1117 - named talent builds from client export strings, `.bots talents`, Holy Armaments (item 1117)

Slice `slice-i1117`, Maisara Caverns (map 2874, Normal), level 90. Two parties, each in its own instance copy:
Ktanka/Kholya/Kmagea and Ktankb/Kholyb/Kmageb (Protection Warrior 73, Holy Paladin 65, Frost Mage 64; item 1118's
recipe cut to two parties). Kholya runs `holy-herald-mplus`, Kholyb `holy-lightsmith-mplus`, set only through
`.bots talents`. `create.sh`, `character level <name> 90`, `bots spec`, `party.sh`, `gear90.sh`, then
`pull.sh <label> 2874 -878.1 393.8 156.8 248684 3` per pull (both parties at once). `Bot.Rotation.Debug = 1`.
Maisara Normal needs WorldState 29798 = 1: a TEMP world migration set it for the run and is reverted on the branch.

- `knows.sh`: `.bots knows` of 156322 / 1289728 / 432459 / 375576 / 85673 and `.bots talents <healer> list` per healer;
  `knows-1-spec-build.txt` (both on the spec's Zygor Lightsmith build), `knows-2-named.txt` (after `.bots talents`),
  `knows-3-after-relog.txt` (after `.bots logout` + `.bots login`), `knows-4-after-clear.txt` (Kholya cleared).
- `busy.txt`: busy share per pull and healer (item 1073's busy.py). `casts.txt`: resolved rotation casts per pull and
  healer, deaths, posture, the Lightsmith armament sequence, every talent event.
- `acceptance.check` / `acceptance.txt`: `observe slice-i1117 check --since-boot acceptance.check`.
- `65_holy.dsl`: the rotation source compiled into `sql/updates/characters/master/2026_11_23_02_characters_bot_rotation_i1117.sql`.
