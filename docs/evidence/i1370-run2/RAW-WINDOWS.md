# i1370-run2 raw windows

Slice i1370b, binary e65e11117281 (the in-time, over-time and reset runs; the first runs on 01053c368f and 4d6d4799c1), character Rayna (guid 8, level 90) with framework bots Agdem 15,
Sarsam 19, Vpdkrune 82, Vpdkrunf 83 in one party in Kings' Rest. The tests and the check in this set ran against those
boots; the raw output is archived outside the tree under stacks/evidence-archive-2026-12-03/docs/evidence/i1370-run2/:

| file | md5 | what |
|---|---|---|
| addon-wip-MythicPlus.lua | ab590d365cfd79a9f25775498a2631f0 | the slice's WowTestHarness module that records the Mythic+ probes |
| after-intime-20261203T220610Z.wth.log | 1c4d0abb0c58778608197fbbd34f4479 | after-intime.test: completion onTime true, upgrade 3, owned keystone 5, season best level 2 |
| after-reset-20261203T221150Z.wth.log | f45464723760f8b59f57618a50166c74 | after-reset.test: keystone 249 +2 after the reset |
| check-output.log | fe0601f39bda8a22935b9b61aca63596 | observe i1370b check keystone-run.check: 13 passed, 0 failed |
| completion-banner-probe.png | 8b7587c1dc074d881abf48303f15f7d8 | supporting: completion banner from .mythicplus probecomplete |
| death-addon-dump.json | 85a78655a5a46432f8446b8eaaca021b | WowTestHarness dump after the first death test (deathCount 1, deathTimeLost 5) |
| intime-run-addon-dump.json | db3e8e7d2c3a9117865a695db6bd1f2f | WowTestHarness dump of the in-time run: the client's Mythic+ probes during the chat messaging lockdown |
| mplus-probes.py | 3a4acfd0f448fd95d740487398a9d5b9 | helper script |
| probe.sh | c9a73df7dfd8c1b8b6bb59edcecd1b81 | helper script |
| run-intime-20261203T220404Z.wth.log | 94b0514093a1760bb64beb18943f9f4a | run-intime.test first pass (stopped on a wait-log armed after its line; the run went on) |
| run-overtime-20261203T220845Z.wth.log | 86c383c5d277b73d27bd46eb25640211 | run-overtime.test: +4 over time, onTime false, owned keystone level 3 |
| run-reset-20261203T221051Z.wth.log | adb7bb44c75240f7da5e09b5b3323fde | run-reset.test first pass (wait-log armed after its line) |
| server-mythicplus-lines.log | cad7f6cca8061eb2762d15c012c71a0e | every Mythic+, CMSG_START/RESET_CHALLENGE_MODE and WTH reply line of all slice boots |
| start-20261203T215400Z.wth.log | 46c4c4387b32c200fc03611b45ad242d | start.test: Font of Power opens the keystone frame, slot, activate |
| tracker-timer-deaths-forces.png | bef0bbc423ff16b7763bae3be19082df | supporting: tracker Level 2, timer, 4 deaths, Enemy Forces 69% |
