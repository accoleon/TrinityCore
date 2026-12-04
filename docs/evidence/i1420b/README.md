# Future of the Flights 65998 at step_order 186 (Intro & The Waking Shores)

`events.txt`: rows of the slice's `logs/worldserver/bots-events.sqlite` (ids, bot, UTC time, kind, position, payload)
for Nestpalthree (baseline build 58901913f06a), Nestpalfour and Nestpalfive (fix build 6c9897f8b800), all staged
with the task's block at step_order 186 (index 323).

- Baseline, clutch whelplings alive (Nestpal, id 2379): 191884 credited on arrival at (4164,252), step 323 done.
- Baseline, third-clutch whelplings killed 12:42:24 by Nestpaltwo (respawn 300 s): Nestpalthree step 323 done at
  (4164,252) after 89055 ms with no 191884 credit (id 7657), cursor to 326 - the live failure.
- Fix, whelplings alive (Nestpalfour): 191884 0->1 at step 323 (id 11688), step done (11689).
- Fix, third-clutch whelplings killed 12:50:51-12:51:02 by Nestpalfour: Nestpalfive 191884 0->1 at (4164,252) at
  step 323 (12627) from the new Ruby Dragon Eggs 99465999, step done (12628), kills to 9/9 (15606), step 326 done
  (15609), step 328 opens (15612).
- Nestpalfour step 326 failed hop_failed walking to whelpling spawn 99029849 (4118,101,43) (15842/15844) after the
  target layer marked that spawn unreachable (15684): open.
