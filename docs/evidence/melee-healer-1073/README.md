# melee-healer-1073 - Holy Paladin and Mistweaver as melee healers (item 1073)

Slice `slice-i1073`. Party A: Halsey (Protection Warrior 73, tank), Lumira (Holy Paladin 65, a fresh `.bots create`
bot: Amelia's talent config is a non-bot build `BotTalentMgr` does not edit, so she got no talents at 90),
Waylen (Frost Mage 64). Party B: Wgwarr (73), Jayson (Mistweaver 270), Wgmage (64). Strategy `native`,
`Bot.Rotation.Debug = 1`. `pull.sh <label> <map> <x> <y> <z> <entry>` stages both parties at once (each in its own
instance copy), console lines through `con.sh`. Reader: `busy.py` (item 1032's, plus the Mistweaver and Holy 90
spell ids) over `stacks/active/slice-i1073/logs/worldserver/bots-events.sqlite`, `--since <pull start ms>`.

- `baseline-sfk22-busy.txt`, `baseline-sfk90-busy.txt`: the bots tip (1e13c5e1fd) with the old native rows.
- `after-sfk22-busy.txt`: pulls 1-7 at level 22 (pull 1 before the threat-ceiling exemption, pull 2 a wipe of
  party A to a Corpse Eater pack in its instance copy, pulls 4-5 before and 6-7 after the Rising Sun Kick move).
- `after-sfk90-busy.txt`: three pulls at level 90 in Shadowfang Keep (pull 1 before the Holy Power fix).
- `after-sfk22-posture-casts.txt`: `Combat.spacing.posture` rows and cast counts per spell (4th column: casts on a
  party member) for pulls 4-7.
- `knows-*.txt`: `.bots knows` reads. `knows-22-Lumira.txt` is the read after the restart that re-applied her
  level-22 build (13 ranks); `knows-22-Amelia.txt` is a leveling paladin with no talents.
- `setup.check`: the migrations applied and the tuned rows loaded.

Maisara Caverns (map 2874) was not reachable: `.bots place Halsey 2874 -945 430 155` ->
`TRANSFER_ABORT_DIFFICULTY (8), arg 1, MapDifficultyXConditionId 3844` (MapDifficulty 5858 Normal ->
PlayerCondition 142014 "This dungeon is not currently available on Normal difficulty.", WorldStateExpression
49495 = WSE(48494) == 1 and WorldState 29790 == 0; 48494 = WSE(46002) or WSE(44171) or WorldState 29798 == 1).
