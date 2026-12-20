# i1903be: +24 gaps against Rq8vjW6TXLaMwYPA#1 (Den of Nalorakk): per-hit, tank sustain, pack stacking, keystone lust

Base: slice/i1903bb cbf3ea4d9b8. Run 4: three concurrent copies (a, b, c) of `../i1903ai/den-key24.stage` at +24 on
dfc596fe93b0 (lust order + Refreshing Drink). Readers: `perhit.py` (new), `../i1903bb/ours_table.py` (`after-run4-<x>.txt`).

## Gap 1: single-target per hit on the Spirit of Hunger - no defect; the reference's spirit1 window is the outlier

`perhit-before.txt` (`perhit.py ref.json ref-hoard.json i1903ba.sqlite i1903bb-run5.sqlite`):
- Ours per hit is the same at +2 and +24 and on every trash entry, the Spirit of Hunger included (Dispatch 75-82k on
  241813/241808/245855/241816/241814 at +24, 67-90k at +2; Between the Eyes 90-110k / 78-136k; Tiger Palm 112-145k / 118-153k).
  No creature- or key-level term (armor, resistance, damage-taken aura, affix) acts on our side: Challenger's Might applies
  only its health and damage-done effects (ChallengeModeRun.cpp:724), and every Den trash entry has ArmorModifier 1 and
  ContentTuning 3906.
- The reference's unmitigated per hit (Warcraft Logs unmitigatedAmount: before armor and before the critical multiplier) is
  the same on the Spirit as on The Hoardmonger: Dispatch 108k/76k vs 84k, Between the Eyes 118k/100k vs 118k, Tiger Palm
  225k/175k vs 156k. The spirit1 "per hit" figures (Dispatch 196k, Tiger Palm 186k, Between the Eyes 200k) are medians of
  3-11 hits at 0.44-1.0 critical share in the opening burst (Adrenaline Rush, lust, potions), not a per-hit level.
- Blade Flurry 22482: ours 13.1-13.8k mean per hit, reference 13.8k median amount (spirit1), 10.8k (pull10): in band.
- Ravage per target ours 120-209k vs the reference 36-64k: the reference's Ravage hits 13-14 targets per volley
  (square-root scaling), ours 1-3.
The remaining per-hit gap is the known 0.75-0.85 pre-armor stat/critical gap of i1903ay, not this creature.

## Gap 2: tank sustain

- **Refreshing Drink 1265145 never healed: fixed.** Bring Me Another rank 3 (1265141, SimulationCraft `bring_me_another_3`):
  Celestial Infusion, Celestial Brew and Fortifying Brew tap a Refreshing Drink 1265140 on the monk and nearby allies
  (SpellTargetRestrictions MaxTargets 3) and an Empty Barrel; the drink's first damage taken (SpellAuraOptions
  ProcTypeMask 664232) heals 1265145 (4.0 AP per tick). Nothing applied 1265140 before. Run 4: the Brewmaster's 1265145
  healing (monk and allies) is 11-19k/s in spirit1 and 9-10k/s in pull10 (the reference's 45k/s and 23k/s), 8-100 drinks per
  member across the run.
- Vital Flame, Gai Plin, Celestial Fortune, Gift of the Ox, Elixir of Determination, Purifying Brew rate: proportional to
  the damage the tank takes and deals. The reference tank takes 2349k/s unmitigated melee from 10-15 creatures (199 swings
  in 41 s, 110 dodges driving Anvil and Stave's brew reduction); ours 183-493k/s from 1-3 (28-92 swings). With a pack in
  the spirit1 window (a and c: 88-92 swings, 468-493k/s) our tank self-healing rises to 158-160k/s (i1903bb 27-36k/s):
  Celestial Fortune 36-43k/s, Vital Flame 33-42k/s, Gai Plin 29-30k/s. Elixir of Determination 455179 absorbs 30 % of
  the last purify (the reference's purifies clear 3M+ pools: 13 absorbs = 1.9M in pull10); not changed.
- Creature melee: the reference's per-hit before armor is Thornclaw 1.03M, Spirit 1.73M, Territorial Matriarch 2.56-3.42M,
  Curious Yearling 0.52M. Ours (original + clean = before armor, i1903bb run 5): Thornclaw 0.95M, Spirit 1.58M,
  Matriarch 0.84M, Yearling 0.06M. Matriarch is 3-4x and Yearling 9x under retail while their DamageModifier (1.71, 1.43)
  against Thornclaw's 2.67 predicts Yearling 0.55M (retail 0.52M): our Yearling's melee loses a factor the others keep.
  Not fixed here (open).
- Purifying Brew rule 268_brewmaster.dsl:46 not changed: the reference purifies 10-13/min because its stagger is Heavy
  all pull and Anvil and Stave refunds on 2-3 dodges a second; with our pack size the Light-at-two-charges row is not the
  limit (the charges run out at the end of pull 10 under the same Heavy stagger).

## Gap 3: pack stacking - not changed, measured

Chain 21 (route pull 10) in run 4: party a gathered 18 creatures in 44.7 s ("gathered", tank 82 %), party b stopped at
26.2 s on tank_health (tank 30 %, 9 creatures, 146 yd from its stop), party c timed out at 45.0 s (tank 45 %). Pull 10
AoE volleys hit 2-3 targets (Bladestorm 2.9-3.0, Cleave 2.0-3.8, Acid Rain 3.0), the reference 10-15. All three parties
wipe in pull 10 (a 627 s, b 508 s, c 646 s), the tank first. The gather draws creature by creature along a 58-point
trail; the pack fights the tank on the walk (tank_health stop) and reaches the wait point strung out.

## Gap 4: keystone lust in the controller - done

`_kits/lust_keystone.dsl` and its seven includes are removed; `BotRotationMgr::PlanLustOrders` orders the lust on keystone
trash: in a running key, out of a boss pull, once a creature of `Bot.Controller.KeystoneLustHealth` (30M) maximum health
is in the party's pull, to the member with a lust spell ready within 40 yd of it, 3 s later, no member sated. The
reference lusts at 34.3 s (the Spirit pull), 679.7 s (the Avatar of Determination pull, after Sated ends) and 1436.4 s
(the last boss), all from its shaman. Run 4: b and c fired on the Spirit (order landed 3.0 s after it qualified); a's
order was refused `range` (the healer 40+ yd from the Spirit at the pull), which the in-reach selection (built after
run 4, not yet run) answers.

## Times
Spirit of Hunger kill: b 67.4 s, c 70.8 s, a 114 s (reference 28-34 s). No party reached The Hoardmonger (reference
270 s); deaths per party over the whole run (to the restart at about 900-1000 s): a 13, b 21, c 21.
