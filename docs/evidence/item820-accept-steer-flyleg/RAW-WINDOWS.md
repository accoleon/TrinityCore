# Raw windows (archived outside the tree)

Archive: `stacks/evidence-archive-2026-11-02/docs/evidence/item820-accept-steer-flyleg/`

| file | md5 | window |
|---|---|---|
| baseline-unfixed-Bots.log | 6a2420c30f2ef98e6569145cb5fca23b | unfixed build 076a0a520b: A staging (37 turn-in, 45 accept) and B baseline (accept 176) |
| fixed-B-Bots.log | 170414d5cb4be430b14dfb10e52c008a | fixed build 31950d53c0: B staging, Fly.Enable=1 |
| counterfactual-flyoff-Bots.log | 7d028fbb1a257c3f47a28b20f2ccc185 | fixed build, Bot.Travel.Fly.Enable=0 after `reload config`: B staging |

## Rev 2 (each window copied whole: Bots.log did not rotate in this boot sequence - one file per window)

| dir | file | md5 | window |
|---|---|---|---|
| rev2-A-baseline-counterfactual | Bots.log | 2e16e20da01369c985993271d99d29e8 | binary 076a0a520b (unfixed DoAccept, no B): A baseline + `.bots logout`/`.bots login` counterfactual |
| rev2-A-baseline-counterfactual | Server.log | 272e01c30044d738fef27cfde612d48c | same boot |
| rev2-A-baseline-counterfactual | bots-events.sqlite | a84894592f1c0f35075c30453e65bc07 | sqlite `.backup` of the slice file at the window end |
| rev2-A-fixed | Bots.log | 3f98644dac0361a5a9141edc95a59ab1 | binary cd79a10e3b (fix A): same staging |
| rev2-A-fixed | Server.log | 891c353481c64705d7026b062dd47387 | same boot |
| rev2-A-fixed | bots-events.sqlite | 523eef968f28b5f9797c3dcf306a93c3 | `.backup` at the window end |
| rev2-B-keptleg-Bonly-build | Bots.log | 3fb5d8a8036f2cca63fefec85d4141d0 | binary cd79a10e3b+ (dirty: BotQuestMgr.cpp at 1982500e0f = B without A): A staging, kept/landed lines 525-570 |
| rev2-B-keptleg-Bonly-build | Server.log | a0ad8732570561a8f07da151eb9a344f | same boot |
| rev2-B-keptleg-Bonly-build | bots-events.sqlite | e3e64e9e1d547d73a7463319086ff65b | `.backup` at the window end |
