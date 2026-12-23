# Loose creatures in Den of Nalorakk: who they strike and why

Read on 24 recorded keys and 15 Warcraft Logs keys, no key run. `tables/deaths.md` the deaths by cause, `tables/loose-seconds.md` the seconds
ours against the logs, `tables/shoot-target.md` Shoot, `tables/grip-taunt.txt` Death Grip, `tables/taunt-choice.txt` the taunts spent on a lighter creature.

| change | where | what the recorded keys show |
|---|---|---|
| the tank goes to a member that fights on its way back | `BotRecoveryRules::JoinsFight`, `BotRecoveryOrders::PlanRun` / `Execute` | 37 runs of swings, 9 deaths among those the reader follows; at running speed over a path a quarter longer than the straight line the tank is there before 7 of the 9 |
| the pick-up order and the stops read the creature's real blow | `BotRotationMgr::BlowOf`, `LooseFactsOf`, `PlanLooseStops` | `loose_stop.swing_share` was 0.02 to 0.04 for every creature. 5 of 746 taunts and grips went to a lighter creature within 2.5 s of a heavy blow, 2 of those blows killed |
| a creature with a deadly blow is stopped beside the tank too | `BotPickUpRules::NeedsStop` | rule only |
| area damage leaves a heavy hitter on the tank to its first strike, 8 s at most | `BotStandOpener::LeavesToTank`, `BotDungeonMgr::AreaOpenAllowed`, `OpenAllowed` | 5 to 8 s a key in which such a creature is unstruck: the upper bound of the damage held back |
| Death Grip taunts a creature immune to its pull | `spell_dk_death_grip_initial` | logs: 120 casts, 120 taunts 51399, with IMMUNE pulls on Nalorakk, Avatar of Determination and Grizzled Warbringer. Ours: 8 casts on Spirit of Hunger and Avatar ended IMMUNE, without a taunt |

Death Grip, gripped creature known by its guid: 7 of 43 struck a member within 6 s, 0 of 98 after Dark Command. Three of the seven are the immunity (two casts
on one Avatar, one on a Spirit). Two more, nb/ab 1779.3 and mj/aa 1661.8, are creatures on whose list the tank reads 0 while its own threat is the
list's highest: its entry is offline (`ThreatReference::ShouldBeOffline`). That happens in 3 picks of 24 keys, all near (4848,-4862), and its cause is not known. In the last two the creature's swing came 0.35 s after the grip
(mj/ac 144.2), or the cause is open (nb/ac 1778.4).

Not read on a server: the Join walk, the area hold and the grip's taunt have not been seen in a fight.
The readers take the event pickles named in `RAW-WINDOWS.md`; their paths are those of the machine they ran on.
