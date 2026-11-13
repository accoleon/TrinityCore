# Item 946 - a bot seated on Crowley's Horse 35231 (14212 Sacrifices)

Staging: `stage.sh slice-i946 Bswar Bsmag` (Worgen warrior / mage, level 6, `.bots mode staged`, 14293/14294
rewarded, 14212 re-added, guide step_order 36, put back at Crowley's Horse 44427 once step 100 opens - see the
script's comment on the 44429 talk row). Slice config: `Bot.StartFastForward.Starts` without `Worgen` (else a
Worgen bot on map 654 is fast-forwarded off Gilneas) and `Bot.AutoLogin.Max = 6`.

Arms: baseline 3a523730a5 (run 2), fixed 1 c9fe3bb38e (run 4), fixed 2 e74af1e4ae (run 6); `ride-windows.txt`
is one row per boarding, `acceptance.check` is the fixed-arm 2 log check (`observe slice-i946 check --since-boot`).
