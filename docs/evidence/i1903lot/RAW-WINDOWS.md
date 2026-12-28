# Raw windows

Slice i1903lot, archive runs 2 (wave1.stage) and 3 (wave2.stage, wave2-sentinel.stage).

- 8789ac73f0279d873f3c7884a1ec3610  /home/accoleon/wowmidnight-runtime/evidence/i1903lot/bots-events.sqlite.zst
- 732e46a6caf53ea44b1c1008846c35b8  /home/accoleon/wowmidnight-runtime/evidence/i1903lot/wave1-server.log
- c4d9548160562ce476ad33c2023a3f50  /home/accoleon/wowmidnight-runtime/evidence/i1903lot/wave2-server.log

`wave2-server.log` starts at a `reload config`, which opened Server.log anew: the completion lines of instances 1 and 2 are not
in it. Their chest openings and kills are in the archive (run 3). Instance 4 completed with the slice's `Bot.Loot.Enabled = 0`,
so that its items stayed in the chest and were mailed.
