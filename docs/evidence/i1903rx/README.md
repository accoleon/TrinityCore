# Seconds out of combat, the walk out of a dying fight, the first Harsh Winds

Code only: no key was played. Source: the eight Den of Nalorakk keys of i1903ro (`roaa`-`road` at +20, `roba`-`robd` at +24) and the logs 22980036 (+21) and 26968381 (+24).

- `tables/idle.txt` (`idle.py`): seconds out of combat by place and cause beside both logs; key bd is left out, its party stood down.
- `tables/stands.txt` (`stands.py`): walks out of a dying fight in which the tank stands, by what keeps it (`BotDungeonPrepRules::WithRiders`, `FinishesLeftover`).
- `tables/refused.txt` (`refused.py`): seconds under each answer that keeps the next route pull from a fight.
- `tables/firstwind.txt` (`firstwind.py`): seconds in the first Harsh Winds a member (`BotShelterPlan::StandsBeforeReach`).

The readers take the directory of i1903ro's readers (`lib.py`, `mj.py`, `keys.py`, branch `slice/i1903ro`), beside a checkout of `docs/evidence/i1903ky`, and the pickles `RAW-WINDOWS.md` names.
