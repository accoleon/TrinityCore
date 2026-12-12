# i1769 raw windows

Container stderr of wow-i1769-worldserver (ASan+UBSan RelWithDebInfo, clang-19), archived outside the tree:

| file | md5 | window |
|---|---|---|
| stacks/evidence-archive-20261211/docs/evidence/i1769/baseline-worldserver-stderr.log | bcf806acf1548e5450013ab506c5b204 | e8d8613659 build: two boots, stage 3420-raid-finder-sszorak.stage, 300 s idle |
| stacks/evidence-archive-20261211/docs/evidence/i1769/rerun-worldserver-stderr.log | c82b728e3b3acf463f5e81db957424d2 | 1469d799df build: boot, RASession::Send crash and restart, stage 3420-raid-finder-sszorak.stage, 300 s idle |
| stacks/evidence-archive-20261211/docs/evidence/i1769/final-worldserver-stderr.log | 8e2b95a73db3a41c1e85a9e7859fa08b | 6d6d3f1821 build: 3 boots, stage 3420-raid-finder-sszorak.stage, 300 s idle, 2 graceful shutdowns |

The baseline and 1469d799df builds carried an uncommitted `__ubsan_default_options` returning `print_stacktrace=1` in worldserver Main.cpp;
the 1469d799df build also carried an uncommitted log of the spell ids that hit the immunity shift guards.
The final build carries no uncommitted change.
