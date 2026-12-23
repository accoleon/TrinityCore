# Raw inputs (outside git, under the runtime root's `evidence/`)

| path | md5 | what |
|---|---|---|
| i1903mj/bots-events.sqlite.zst | 839516640ae9922c7bdd61489dddca35 | event database of the six pulls, build 4e9c0cc22f70 |
| i1903mj/Server.log.zst | 0239d5367694136d2091bb67da929b50 | the boss's leaps |
| i1903ml/work/bosses.pkl | see i1903ml | the older stored pulls |
| i1903mr/work/bosses.pkl | 6b31a1fc108beb0568e75b183065fafc | `readers/collect_mj.py` |
| i1903mr/work/logs.pkl | 1fef9e6ced27c5bb8eb4250b2d457a38 | `readers/logs.py`: the eight logged runs |
| i1903mr/work/sets.txt | 65cddf0b9734499549707c78c9526eec | `readers/cases.py bosses.pkl ../../i1903ml/work/bosses.pkl`: 195 sets, 1449 circles; `sb`, `sw` hold it by group |

`readers/soak_replay.sh WORKDIR GITREV|-` replays them (base: 1fd38456b6e).
