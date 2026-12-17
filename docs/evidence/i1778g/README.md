# The first-gather Refreshment Table taken in every raid (raid finder wing 3316: Nek'zali 3470, The Twin Fangs 3421)

Stage: `docs/reference/wcl/3470-raid-finder-nekzali.stage` (the item 1823 roster: 25 bots, `finder 3316`, five mages,
seven healer specs), one fresh copy per raid with `--suffix`, five raids per side in one wave, every raid from the
entrance through Nek'zali to The Twin Fangs kill. Slice config `Bot.Raid.Enabled = 1`, `Bot.Debug.SpellHits = 1`.
Base = bots f48e71438a (raids pa-pe, events run 2); after = slice/i1778g 4febde2e09 (raids qa-qe, events run 3).

## Cause

The entrance settle (`run.Entry`) ends inside `PartyHoldHolds`, which `UpdatePuller` asks at the walk. Earlier in the
same `UpdatePuller` call `ConjureHolds` and `EntryQuestHolds` returned false because both stand down while `run.Entry`
is set. So on the tick the settle ended (`Group.run.sync result=over`) the guided walk sent the puller its first leg
to (27, -6), 72 yd from the gather (`Travel.steer leg caller=dungeon_guide_path` in the same tick,
`base/puller-at-settle.txt`): the puller's entry quest walk could not replace the leg's point motion, the puller
reached (27, -6) and its entry quest ended `done` after 8.8 s without being accepted; meanwhile every member's take
stopped (`TankLeftGather`), the members followed, and the five Refreshment Tables the mages placed 13.5-15 s after
the settle stood at the entrance out of `BOT_DUNGEON_CONJURE_RADIUS` of everyone, so `ConjurePending` was empty and
`ConjureHolds` held nothing. No `took`, `no_item` or `waited` row is written in that case. When the steer refused the
leg (`steer blocked` in i1778f fa/fb/fd) or the entry quest walk overrode it (base pa) the gather held and the tables
were taken.

Base rows (bots-events run 2): pb sync over #6025, leg #6028 (same tick), entry quest `done` 8.755 s at (27, -6)
#10119, tables placed #11219-#11567, no take; pc #9916 / #9919 / #13899, placed #15407-#15840; pd #13604 / #13607 /
#18702, placed #20331-#20651; pe #18404 / #18407 / #21657, placed #24827-#25956. The same in i1778f (fc, fe, gd, ge:
the leg at the settle, entry quest done after 10.5 s at (27, -6)).

Second finding: Doukrath (Guardian druid, Bear Form) gets `no_item` from every Refreshment Table (spell 167143 has no
shapeshift attribute); with five tables it walked to each in turn and the conjure hold waited its 30 s bound
(base pa: no_item #7999, #10857, #13690, #14882, `waited` #15204 at +31.4 s).

## Fix (`src/server/game/Bots/BotDungeonMgr.cpp`)

- `PartyHoldHolds`: on the tick the settle ends (ready or the safety net) the walk and the pull hold for that tick
  (not when the pick is `engaged` or the puller is in combat), so the next tick asks `ConjureHolds` / `EntryQuestHolds`.
- `UpdateConjure`: a use that gave nothing marks every placed object that gives the same item as taken for that
  member, so the hold does not wait its bound on walks to the other tables.

## Result (`base/gather.txt`, `after/gather.txt`, `.json`; `scripts/gather_mana.py`)

| raid | first-gather take | healers took | first pull | trash pulls | healer min at trash pull start: worst / median | trash pulls with a healer under 50 % | Nek'zali s | Twin Fangs s | deaths (run) | wipes |
|---|---|---|---|---|---|---|---|---|---|---|
| pa | 24 took, 4 no_item, waited 30 s | 7/7 | +42.2 s | 27 | 71.8 / 100.0 | 0 | 141.3 | 189.6 | 0 | 0 |
| pb | none (placed, not taken) | 0/7 | +65.2 s | 28 | 39.3 / 94.1 | 1 | 141.4 | 204.6 | 3 | 0 |
| pc | none (placed, not taken) | 0/7 | +65.1 s | 25 | 40.1 / 94.9 | 1 | 145.0 | 210.6 | 1 | 0 |
| pd | none (placed, not taken) | 0/7 | +65.0 s | 28 | 40.3 / 95.2 | 1 | 143.1 | 203.1 | 1 | 0 |
| pe | none (placed, not taken) | 0/7 | +65.2 s | 27 | 44.6 / 95.4 | 1 | 144.7 | 212.2 | 1 | 0 |
| qa | 24 took +13.7-15.5 s, 1 no_item | 7/7 | +39.6 s | 28 | 89.6 / 99.3 | 0 | 135.8 | 204.6 | 0 | 0 |
| qb | 24 took +13.5-14.7 s, 1 no_item | 7/7 | +40.6 s | 28 | 74.2 / 98.5 | 0 | 143.1 | 201.7 | 0 | 0 |
| qc | 24 took +13.6-15.5 s, 1 no_item | 7/7 | +39.6 s | 27 | 66.8 / 98.2 | 0 | 139.1 | 197.8 | 0 | 0 |
| qd | 24 took +13.7-14.4 s, 1 no_item | 7/7 | +40.8 s | 27 | 91.2 / 99.7 | 0 | 145.8 | 228.2 | 3 | 0 |
| qe | 24 took +13.5-14.5 s, 1 no_item | 7/7 | +41.1 s | 27 | 79.2 / 96.7 | 0 | 141.8 | 207.9 | 0 | 0 |

(times from the raid's settle `over` row; the healer minimum is the `Group.pull.pull pulling` row's `healer_mana_min`.)

- Base: 4/5 raids placed and never took (0 took rows); their healers stood at 5-15 % mana at the gather
  (`healer_hold held` #14696 in pb), the healer hold gave up and the first trash pull opened with a healer at 39-45 %.
  After: 5/5 took (120 took rows, every healer of every raid), 0 placed-not-taken, no `waited`.
- Trash pulls, all raids: base worst 39.3 %, median 95.7 %, 4 started with a healer under 50 %; after worst 66.8 %,
  median 98.9 %, 0 under 50 %. Boss pulls: base worst 97.9 %, after 95.5 % (qa Nek'zali), both medians 100 %.
- Deaths: base 6 (Twin Fangs 5: Ithraz 1308556 x3, Vexhul 1308556, Vexhul 1294976), after 3 (all qd Twin Fangs,
  Vexhul 1303196 within 0.1 s); wipes 0 and 0. Kills 10/10 both. Nek'zali median base 143.1 s, after 141.8 s (item
  1823's 139.2 s); Twin Fangs median base 204.6 s, after 204.6 s (item 1823 rounds 196.9-214.3 s, 205.0 s).
- Unit tests: `unit-tests.txt` (whole suite 3127 assertions / 184 cases pass).
