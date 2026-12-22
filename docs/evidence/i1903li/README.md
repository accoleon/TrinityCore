# i1903li: which harmful auras are dispelled, when and by whom

Offline, over the stored archives (party run 12 `../i1903jx/`, `../i1903la/`, `../i1903ks/`) and the seven logged +24 runs. No party run of this slice counts as a result: the corrections are tested in the merged run.

| file | content |
|---|---|
| `dispels.txt` | every dispellable harmful aura: number, share dispelled, median, 90th percentile and longest time to it, what ended it, by whom, ticks, damage to the bearer and to members beside it; logs, then ours |
| `causes.txt` | each aura that ran past 2.05 s and where its time went (Cryo Surge, Glacial Torment in party run 12; Toxic Spores in the Holy Paladin group) |
| `hunger.txt` | Insatiable Hunger in the logs: stacks, seconds, remover, bearer |
| `readers/` | run from a directory with the unpacked archives; `fetchd.py` first |

## Measured

| aura | logs | party run 12 at +24 | at +20 |
|---|---|---|---|
| Cryo Surge 1239860, dispelled | 56 of 63 (0.89) | 52 of 54 (0.96) | 49 of 54 (0.91) |
| median / 90th percentile, s | 1.2 / 2.0 | 0.9 / 7.9 | 0.7 / 4.1 |
| ticks an aura | 1.7 | 3.1 | 3.2 |
| past 2.2 s | 3 of 63 | 16 of 54 | 13 of 54 |
| Glacial Torment 1235549, dispelled | 40 of 84 (0.48) | not reached | 44 of 69 (0.64) |
| median, s | 1.7 | | 1.8 |

Share and median were met before any change. What differs is the tail of Cryo Surge.

## Causes

- Cryo Surge is a periodic dummy: its script casts 1239871 each tick, about 28 % of a member's health. The dispel plan, `dispellable_dot`, the rogue's Cloak of Shadows row and the healing projection read no loss from it, so the healer's rows cast up to five
  heals first and the order ended `busy`; 13 of the 30 late ones are this, a missing order or a stun.
- 17 of the 30, and all 38 late Glacial Torments, waited for the 8 s cooldown after a cure of the same aura on another member. Two Cryo Surges within 8 s: 11 of 48 at +24, 4 of 56 in the logs (more Revenants fought at once). No other member of the group removes magic. The logs' Glacial Torments
  show the same second group at 9 to 10 s and the same third one that runs its 16 s.
- No late one waited on a cooldown spent on a lesser aura.
- The Holy Paladin does cast Cleanse: 14 Toxic Spores at +20. The Spores left on had the healer dead (25 of 49), 42 to 317 yd away (11, most on the way back from a death) or out of its reach once ordered (1), on cooldown (11), and once
  no order while the tank was still collecting mushrooms.
- Insatiable Hunger 1238801 takes 15 % maximum health a stack. Logs: one stack removed 20 of 62 times, two stacks 7 of 8. A Druid removed one stack 6 times, always its own, and two stacks twice.

## Enemy buffs

Mother's Wrath 1238053 (enrage) is the only one the logs' groups take off: 6 to 10 times a run with Shiv, Soothe and Pressure Points. Ours in party run 12 (twelve keys): Shiv 116, Paralysis 143, Soothe 73 casts, which counts every use of Shiv and Paralysis. Bestial Wrath 1246865 is never removed in the
logs. The archive holds no record of an enemy's buff ending, so share and time are not known on our side.

## Corrected

| rule | where |
|---|---|
| a periodic dummy's ticks count as the damage its script deals, learned from the first tick that strikes a bearer | `BotHealPredict::DummyTickSpell`, `PeriodicTickHit` |
| an order for an aura that still takes 40 % of its bearer's health goes before the heals, unless a member at 25 % or less is about to die | `_kits/dispel_heavy.dsl`, row in `264_restoration.dsl` |
| a healer that was busy, stunned or silenced is asked again at once when nobody else can cure (before: 2 s later) | `BotDispelPlan::PlanDispels` |
| an aura that kills its bearer goes before stacks of lowered maximum health | `InOrder` |
| a maximum health loss under 25 % is a healer's cure only (`Config::DealerLoweredPct`): one stack of Insatiable Hunger is left by dealers and tanks, two are not | `Light`, `Lane::OnlyLight` |

Not corrected: the 8 s cooldown. A second Cryo Surge or Glacial Torment inside it waits unless a rogue's Cloak of Shadows is ready, which Cryo Surge now triggers too.

## What shows it in a run

- `controller.order` with `kind` dispel carries `loss_pct` and `lowered_pct`. For aura 1239860 `loss_pct` is above 0 (the first order after a server start may read 0). A non-healer's order for 1238801 never has `lowered_pct` under 25.
- `rotation.dispel_cast` with `line` 187 is the Restoration Shaman's row ahead of its heals; 207 is the later one.
- `heal.projection` names `1239860>1239871` among a bearer's periodic sources.
- An order refused `busy` is followed within about 0.1 s by one with `replaces` set to it.
- `readers/table.py` and `readers/causes.py` give the shares, times and causes of a new archive.
