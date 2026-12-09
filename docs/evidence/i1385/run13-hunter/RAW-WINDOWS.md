# Raw windows (archived, not in the tree)

Archive root: `stacks/evidence-archive-2026-12-08/docs/evidence/i1385/run13-hunter/`

| file | md5 | what |
|---|---|---|
| Server.attempt1.log | 1c93f786087a94f175ec847c40aed0c5 | boot 8 (code 6892309d6c): pull 2 The Coiled Altar kill 391.2 s; Ula'tek pull from t=0 to t=1193 s, shared health frozen at 60.5% from t=244 s (still IN_PROGRESS at copy time) |
| bots-events.attempt1.sqlite | 200339029754216e2e302d8b5cd15101 | `sqlite3 -readonly ... .backup`: run 6 (code 9a3d7e3a1c, the interrupted Coiled Altar pull 1) and run 8 (pull 2 and the Ula'tek pull) |

Staging: run 12's set as one stage file (run13.stage, stage.out): this clone's pool bots Maddox (paladin, guid 91), Layton
(hunter, 92, Marksmanship) and Elroy (rogue, 93) stand in for run 12's Benes, Gregory and Maddox (a Benes here is a guid 97
monk outside the set). staging.sql (staging.out) and restage.sql (restage.out, restage.attempt1.out) were applied with the
worldserver stopped; eight stopped bots got `bots resume` before `./stack.sh party` (party.out); `bots spec Korban 256`
was sent after the stage file. The same nine off-hand `.bots give` lines as run 12 stay refused (inventory result 13/20).
The first boot with the staged set (run 6) formed the raid on code 9a3d7e3a1c; its Coiled Altar pull was interrupted by the
rebuild that added the pet catch-up, and restage.sql ran before boot 8.
