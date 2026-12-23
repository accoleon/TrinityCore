# i1378j: progress of a Normal Prey hunt, measured from 28 retail videos

`normal-hunts.txt` lists every video hunt: event times with kind and the crystal's state change. Kinds: T trap disarmed,
R Remnant of Anguish opened, A ambush survived, P Riposte, W world quest, C Coalesced Anguish killed; `*` is an event
whose "+Hunt Progress" text was not read but whose currency toast or ambush was. `cut` hunts are edited videos and not
used for the fit.

- Reading: text recognition at 2 frames per second (`tools/ocr.py`), the cast bar before each "+Hunt Progress"
  (`tools/label.py`), currency toasts without one (`tools/scan.py`), the crystal's red value for its state; doubtful frames
  by eye (`tools/fix.json`).
- Fit (`tools/intfit.py`): whole amounts of 100 against the state after every event. A sum that is too high cannot come
  from an event the reading missed, one that is too low can, so three weights of the two were tried; a range is the
  union of all amounts within 10 % of the best. The chosen amounts agree with 82 % of the states, the earlier ones with 52 %.
- `sources.txt`: the server's lines for a rare kill, world quests and a lost ambush; `hunts.txt`: four whole hunts.

`hard-hunts.txt` and `nm-hunts.txt` (Nightmare) hold the same reading of Hard and Nightmare videos; nothing in the SQL uses them.
