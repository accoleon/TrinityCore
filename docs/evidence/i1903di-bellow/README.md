# The Hoardmonger's bellow at +24: heals through the tick train, and the near-death release

Recipe: `mplus-run play i1903di --dungeon den-of-nalorakk --refs all --levels 24x7 --out .../i1903di/w1 --until 900 --down`, build 951aa41ed9ca,
`AllowTwoSide.Interaction.Group = 1`, `Bot.Dungeon.CarriedBossMaxChance = 0.45`.

One of the seven parties fought him (route `blood`, Holy Paladin healer): a kill after 293 s, 7 bellows, no death. The other six did not reach him
within 900 s (`reached_wave1.txt`), so the set does not show the change for a Restoration Shaman healer or after 260 s of a fight.

- `bellow_check.py` DB: `before_wave3.txt`, `wave1.txt`. `log_bellows.py` LOGS.pkl: the logs' side, `log_bellows.txt`.
- `guard_uses_wave1.txt`: `../i1903dc-guard/guard_uses.py`, the whole keys.
- `blow_orders.py` DB...: heal orders by the hit that drives them (0: the ticks already on a member) and the healer after each bellow.
- `replay_near_death.py` WAVE2 WAVE3: the release rule against the damage that landed. It foretold 10 of 157 and 11 of 115 releases; the wave did not
  show such a drop. It leaves out the projected list the server reads, and judges a party cooldown by its caster's health only.
- `releases_by_kind.py` DB...: `guard_spent` was written after the use, so a free first charge read as a spent reserve in every wave here. a3a0e19df75
  corrects the row; no wave has run with it.
- `trash_deaths.py` DB...: deaths before the first boss, by route, beside waves without this change.
