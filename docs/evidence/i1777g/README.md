# i1777g: the predicted TARGET_DEST_CASTER area centre (item 1777)

Fix: `BotRotationMgrTick.cpp` `IncomingShare` takes the caster as the area centre for any predicted kind whose TargetA is
`TARGET_DEST_CASTER` (it was resolved only for a cast bar). One slice, two boots: run 3 = bots 82da7abe87 (raids ba-be),
run 4 = bf48adc1e6 (raids aa-ae, the before wave's bots logged out with `park-b.stage`). Wing 3316, stage
3470-raid-finder-nekzali.stage, five concurrent raids per wave, `Bot.Raid.Enabled = 1`, `Bot.Debug.SpellHits = 1`.
Raid aa was staged ~1 min after ab-ae (the first stage call did not start).

Files: `timeline.py` / `timeline.txt` (members per predicted entry), `b-packs`, `a-packs`, `compare-b-a.txt` (packs.py,
compare.py of i1777e), `orders.txt`, `unit-tests.txt` (whole binary, 3345 assertions, all passed), `deadly.txt`.
`processing`: `IncomingShare` is in an anonymous namespace and needs a live Unit: no unit test.
