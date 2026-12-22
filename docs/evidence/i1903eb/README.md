# i1903eb: what the reference has at the second Ravenous Bellow (1234681) and we do not (item 1903)

Offline run: no party was staged. Every change is checked by build, boot, unit tests, database rows and data; its effect in a fight is
not measured. Reference: ten +24 kills (`ref-members.txt`). Ours: i1903dj run 8, 9 and i1903dh run 3, 6, first pulls
(`ours-members-dj.txt`, `ours-members-dh.txt`).

## Where the 266k of absorb comes from

Soulcoil Barrier 1307578 is the use of the trinket **Soulcoiler Ritual Vessel 270162** (use 1291894, amount on the equip aura
1291885). Our healer wears it. In 54 uses in the two archives none was in a Hoardmonger pull (`vessel-ours.txt`): the trinket rule kept
the healer's trinket for gather stands in a running keystone. It absorbs 171k of a non-tank member's hit (mean of 40 members, kills that
did not use it included); all other absorbs together about 90k, most of them from classes not in our party.

## Differences, ranked by damage prevented per member at the hit

| what | who | prevents | ours | cause | change |
|---|---|---|---|---|---|
| Soulcoil Barrier | all five | 150-430k (whole barrier 370-438k) | 0 | never used at a key boss; one to four members shielded a use, random with repeats; absorbed 100% of a hit, not 50% | here |
| Survival Instincts, Feint | Feral, Outlaw | about 430k, 370k | mostly missing in dj | held defensives | i1903du |
| Defensive Stance 386208 with Stance Mastery | Arms | 150k + 127k, in 4 of 10 kills | not used | row only fires while a gather is drawn | exact row below (i1903dr) |
| Avoidance rating | Restoration 520, Arms 322, Feral 66 | 150k, 94k, 19k | 0 | the core never applied the rating | here |
| Versatility on the logged sheet | Brewmaster 1486 against 738, Restoration 1209 against 856, Arms 543 against 264 | about 7%, 3%, 3% | | open, see below | none |

Armor does not count (the bellow ignores it). Health without Rallying Cry is equal. Warding Incense stands on both sides.
Healing Tide Totem 108280 never healed in these archives (fixed on i1903dp): missing healing, not in this table.

## Changes

- `Unit::CalculateAOEAvoidance`: a player's Avoidance rating reduces area damage; the sheet field is set. Within a specialization the
  reference shows -2.12% +- 0.81 area damage per 100 rating; the client's rating table gives -2.72% (`avoid-fit.txt`). It applies to
  every area hit on every player, not only here.
- Soulcoiler Ritual Vessel (`spell_item.cpp`): the five spirits go to five different members; the barrier absorbs half of each hit; a
  specialization that is not a healer gets 0.66 of the amount; an ally's death takes 30 s off the cooldown and shields one member.
- `raid_damage_ms`: time until an engaged boss's next raid damage window lands, -1 for one in the pull's first 20 s. The trinket rule
  uses the healer's trinket 2.5 to 8 s ahead of it at a key's boss. Six of ten reference healers use it 42-47 s in, before the second
  bellow (`ref-vessel-casts.txt`).
- Dispel lane: Poison Cleansing Totem 383013 is a group cure (`BotDispelPlan::GroupCures`), ordered with two poisoned members within
  30 yd, beside the single cures. Rows for Elemental and Enhancement; the Restoration row is below.
- `den-key24.stage`: the gear equals the log item by item; no line changed.

## Toxic Spores 1234846

Data check: 1234846 has dispel type 4 (Poison); 383015's only effect is a dispel of type 4, 100 charges. Nothing in its attributes stops
it; not seen in a fight.

In Rq8vjW6TXLaMwYPA#1 (`ref-dispels.txt`): Poison Cleansing Totem 10 removals, Feral Remove Corruption 2782 6, Brewmaster Detox 218164 3;
median time on a member 2.3 s. The totem goes down 32.4 and 162.9 s in (`ref-totem-casts.txt`). Ours (dj run 8, 9): Detox 50, Remove
Corruption 36, in 16 pulls, no totem. Our healer has the talent (`talent-audit --stage den-key24.stage --bot Shaman`: rank 1). They go out about 0.1 s after the first stack; then both are on an 8 s cooldown and the next
members keep the poison.

## Rows for other runs (both compile; not committed here)

`264_restoration.dsl`, after `include _kits/dispel_assigned.dsl 77130` (**without it the healer never places the totem**; needs i1903dp's
totem script and this branch):

    include _kits/dispel_assigned.dsl 383013

`71_arms.dsl`, replacing the `386164 ... pack_stacked(8, 70)` row:

    when knows(386208) and ready(386208) and in_combat and raid_cooldown_window and not has_aura(118038) and not has_aura(386208) -> cast 386208 self
    when knows(386164) and ready(386164) and not has_aura(386164) and not raid_cooldown_window and pull_gather != 1 and pack_stacked(8, 70) -> cast 386164 self

## Expected at the second bellow, first pulls

Predictions from the medians above and a barrier of about 400k (331k times the healer's Versatility). "All" needs i1903du and the two rows.

| member | after mitigation before | after mitigation now | health lost before | health lost now | health lost, all |
|---|---|---|---|---|---|
| Restoration | 1065k | 915k | 1063k | 515k | 515k |
| Arms | 1073k | 979k | 1067k | 580k | 310-350k |
| Feral | 1091k | 1071k | 1088k | 670k | 270k |
| Outlaw | 1002k, 500k with Feint | same | 962k | 600k, 250k with Feint | 250k |
| Brewmaster | 980k | 980k | 219k | 120k | 120k |

Check with `ours_hit.py DB RUN` and `vessel_ours.py DB`. Also expected: one Vessel use 2.5-8 s before the second bellow lands in each first pull whose cooldown is ready
(a use at a stand less than 120 s before delays it), five members shielded, Toxic Spores ticks per member at 28-61 s from 4.3 to
about 1 with the Restoration row.

## Open

- The logged sheets of the Brewmaster, Restoration and Arms carry 280 to 750 more Versatility than gear, gems, enchants and flask give
  (`ref-gear-stats.txt`); ours match gear plus flask. The source was not found.
- Our Brewmaster staggers about 75% of the bellow, the reference 42% (392k of 939k): ours takes too little (i1903ds's files).
- Weapon oils are not carried: mostly damage, not mitigation.
- Killing blows, the bleed and boss timing were not modelled.

## Offline checks

`mitigation-check.txt` (8 passed), `unit-tests.txt` (334 cases passed, one new for the group cure), `dberrors-diff.txt` (empty: the
last boot's DBErrors.log against the slice's first boot, creature GUIDs removed). Server.log has 53 failed Validate() lines on every
boot, the first one, before this branch's code, included; none names the Vessel. The barrier's five targets, its 50% share and the
Avoidance reduction are compiled and registered but have no unit test and were not seen in a fight.
