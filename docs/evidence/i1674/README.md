Base (async Execute, RegisterBot then SetBotStaged): rounds a,b,c of 25 new + 3 existing bots, DB read straight after the stage:
a: 1 auto of 28; b: 1 auto of 28 (Rqaq, Rqbi are the auto rows); c: 0 of 28. 2 of 75 new rows wrong, before any restart.
Fix (one staged write, DirectExecute): rounds d,e,f: 28 staged of 28 each; after a worldserver restart `after-restart.check` passes (75 staged, 0 auto, 75 online with Bot.AutoLogin.Max = 5).
