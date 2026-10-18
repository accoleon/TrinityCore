# item 702 - BLOCKED at preflight
C++ (commit fce89267a6) + slice conf Logger.spells.cast=3,Server done, built, deployed, worldserver up.
Andra placed via .go xyz. `tools/client-testing/cast-sampler.py slice-cast702 35395 1 --char Andra --target "Training Dummy"` -> rc=2:
cast-sample: refused: the spell is not on the main action bar (slots found: [63]); drag it to a slot 1-12 in the client - never stage it through DB rows
(without --char: refused, 4 characters online: Andra, Trailbot, Furybot, Levelbot -> --char Andra is required.)
Brief says STOP when the slot is not 1..12. No casts done; no excerpt.log.
Needs: a way to put Judgment(35395) on slots 1-12 via the client (drag/C_ActionBar PlaceAction through .wth eval is a client action) or a sampler accepting slot 63 (bar 6 / bonus bar?).
