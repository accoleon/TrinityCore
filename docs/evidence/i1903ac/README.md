# i1903ac: bot stats against the Den of Nalorakk reference players (item 1903)

Base: slice/i1903ab 7ca0c6ac63a. Staging: `den-key2.stage` one copy, before the fix `docs/evidence/i1903ab/den-key2.stage`
(`--suffix a`, build 7ca0c6ac63a), after it `docs/evidence/i1903ac/den-key2.stage` (`--suffix b`, build ecfae8dcd88). Stats read
with `bots stats <bot>` once the party's ready check passed at the Font of Power (`all 5 members ready`), before the insert.
Files: `bots-stats-before.txt`, `bots-stats-after.txt`, `bots-stats-in-combat.txt` (Viadokb, Saedragliaxb on the first pull),
`stat-table.txt`, `ref-gear-model.txt` (`refgear.py`), `ref-vers-at-cast.txt` (`castvers.py`), `ref-vers-steps.txt` (`runestep.py`).

## Scaled enchants and gems (Player::ApplyEnchantment)

- Gem enchant 8157 (Flawless Versatile Garnet): ScalingClass -7 maps to the SpellScaling `Item` column in both
  `GetSpellScalingColumnForClass` and SimulationCraft `util::class_id` (PLAYER_SPECIAL_SCALE7 -> 14), not DamageReplaceStat.
  Item at 80 = 33.63, at 90 = 131.08. SimulationCraft (`item_database::item_enchantment_effect_stats`, `enchant::initialize_item_enchant`)
  clamps the level to the enchant's MaxLevel the same way the core does; warcraft.wiki lists the gem as +14/16 Critical Strike,
  +6/7 Versatility, the level-80 values. The clamp is right; the core truncated (`int32(x)`) where SimulationCraft rounds:
  0.2081 x 33.63 = 6.999 -> 6. Fix: `std::round` on both scaled paths (stat and resistance). Every MaxLevel-80 enchant of the
  stage is the same column (helm/shoulder/chest/legs/boots kits); none gives a secondary stat beyond the gems.
- Flask of Thalassian Resistance: the stage carried 241321 (item level 278: 152 Versatility); the Magisters 241322 and Blood
  Knights 241324 lines are the 295 items (165). `stage-library`'s `Flasks` keeps the first ItemXItemEffect row per aura
  (`setdefault`), while `Potions` takes the highest item level. The i1903ac stage uses 241320 (165).
- Hearty Well Fed: 1285644 and 1233713 have the same effects (effect 8 rating, 9 stamina, 10 primary stat, amounts from Become
  Well Fed 1219179). Hearty Royal Roast 242747 gives 50 primary stat (wiki: "gain 50 primary stat"); ours reads 50 on effect 10.
  Effect 8 reads 0 because the dish gives no rating. No dish in DB2 names 1285644; it is cosmetic for the amount.
- Warding Incense 1271545 is not a player consumable: it is the Den of Nalorakk interactable NPC Warding Incense 257419
  (+5% Versatility, 10 min, group, persists through death; Bear Form or Midnight Alchemy activates it). Ours: creature 257419
  spawned twice on map 2825 (guids 11000454 at 4330.3 -5025.9 100.4, 11000612 at 4188.2 -5175.6 101.4), npcflag 0, no
  ScriptName, no npc_spellclick_spells row: no one can use it.
- Rune of the Versatile Warrior 1287770 (Omnium Folio): ours 83 Versatility per stack (249 at 3 stacks on Viadokb, 166 at 2 on
  Saedragliaxb, `bots-stats-in-combat.txt`). Reference: each applybuff/applybuffstack raises the casts' `versatility` field by
  144-145 (1.44%, ~78-85 rating), each removebuffstack lowers it by 144. In band.
- Arcanoweave Insight 1229746: wearer 80%, one ally 20% of the equip aura 1283697 amount; ours 16 on an ally (80 total).
  Not checked against retail.

## Stats at the ready check (`stat-table.txt`)

Reference = the Warcraft Logs CombatantInfo sheet of Rq8vjW6TXLaMwYPA#1 (at the key start), attack power / spell power = the
median at cast (i1903q). The fix moved versatility +17..+19 (flask +13, gems +1 each) and crit +2..+4.

The 3% target is not met, and the remaining gaps are not in an enchant path:
- The core's gear stats equal the DB2 item math of the reference's own logged items (`ref-gear-model.txt`, stage-library
  GearStats on the CombatantInfo gear): Brewmaster gear-only crit 1053 haste 584 mastery 935 versatility 567 against our gear
  (bots stats minus flask) 1059/584/935/573.
- The sheet differs from that model per stat, not as a total: Brewmaster haste 215 is exactly neck 105 + ring 110; the 369 haste
  of the tier/armour pieces (shoulder 103, chest 62, waist 98, hands 106) is absent from the sheet, while versatility is +919.
  Arms and Brewmaster both read mastery 116-117 below their gear. A buff cannot remove rating, so either the reference's armour
  pieces carry other secondaries than their item ids and bonus lists give, or the sheet is not a reading of that gear.
- At cast, the reference's `versatility` field (`ref-vers-at-cast.txt`) has Arms at minimum 3.00% and Feral 6.00% (Mark of the
  Wild alone for Arms) and steps of exactly 5.00% at Warding Incense apply/remove: the reference's at-cast median includes
  Warding Incense (66% uptime) and the rune stacks, which the ready-check reading has not.
