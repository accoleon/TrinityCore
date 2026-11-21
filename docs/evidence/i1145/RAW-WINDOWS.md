# Raw evidence, item 1145 (shield block amount)

Archived under /home/accoleon/wowmidnight/stacks/evidence-archive-2026-11-20/docs/evidence/i1145/ :

- bots-events.sqlite  md5 b98d9bfe3a6d4c12e1f19b9e1b780394 (run_id 3 = the runs used; Halsey then Fanley, map 34)
- Server.log          md5 becb7b3a837bff531cd4b1a20d4e7ca0
- Bots.log            md5 f452326a4a8206295a172db7d063fc34
- BLOCKDBG.log        md5 4eb2b42dd765a22a707b2eacd05b26a8 (temporary diagnostic line per Player::GetBlockPercent call, not committed: attacker level, ShieldBlock, aura-272 multiplier, ArmorConstant)

oracle-compare.py checks each block row against ShieldBlock 110 (44 shield armor x 2.5), the Brace For Impact stack multiplier (1 + 0.05 x stacks) and the ExpectedStat ArmorConstant at the attacker level.
