# Den of Nalorakk: causes of the unexplained wipes and of the Feast of Misery deaths

Offline reading of the eight keys of `docs/evidence/i1903po/` (`po`) and of the set before it (`no`). No server run.

- `bellow-plan.txt`: The Hoardmonger's bellows, the raid cooldown plan's rows for them and the members' defensives, both sets (`readers/plan.py`)
- `deaths-by-spell.txt`: killing blows with and without an Insatiable Hunger cast in the 26 s before (`readers/bellowdeaths.py`)
- `feint-bc.txt`: Subtlety's Feint, Evasion and Cloak of Shadows against the hits of The Hoardmonger (`readers/feint.py`)
- `effigy-distance.txt`: seconds of living Starvation Effigies by distance from the tank and the members, with and without a target order (`readers/effdist.py`)
- `overlap-spirit.txt`: pulls brought to a running fight with a Spirit of Hunger or Effigy alive (`readers/feastpos.py`)
- `offline-tests.txt`: the end of the offline test run

The readers take the pickles `readers/mj.py` writes from the event databases (`RAW-WINDOWS.md`).
