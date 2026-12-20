# i1903y: keystone preparation at the Font, Skyfury, eating, Arms and Restoration talents (item 1903)

Base: bots 5c73111ea44 fast-forwarded to slice/i1903w c3f6baae91e (Well Fed from the dish data, augment rune and dish in
the dungeon prep; unlanded). One staged copy of `den-key2.stage` (i1903w's) ran to the keystone insert; no other fight
was staged. Talent work is offline: build, one boot (`boot.check`), per-hit math (`perhit-math.txt`).

## Keystone preparation (BotDungeonMgrPrep.cpp `UpdateKeystone`, KEYSTONE_GATHER)

- Once the party stands at the Font, the leader computes each member's stage with
  `BotDungeonPrepRules::KeystonePrepStage` (tests in `tests/game/BotDungeonPrepRules.cpp`, `[dungeonprep]` 25 assertions
  pass): party buffs the group's bots can cast (Fortitude, Arcane Intellect, Battle Shout, Mark of the Wild, Skyfury),
  then the carried consumables' buffs (augment rune, Well Fed dish, flask; a dish being eaten counts until its Well Fed
  lands), then health and mana at 99% or more. The party stage is its lowest member's; each change is a `run.keystone`
  `prep` row, the wait a throttled `gathering` row with the stage and what is missing.
- Consumables wait for the buffs (`KeystonePrepHoldsConsumables` gates `UsePrePullConsumables`). A member short of health
  or mana at the resources stage drinks/eats from its bags.
- Each member answers the ready check from the same test (`ready` / `not_ready` with what it lacks); a failed check sends
  the party back to prepare (twice at most). Preparation is bounded at 75 s (`prep_gave_up`), on top of the 90 s phase.
- At the insert, one `member_at_insert` row (and a Bots.log line) per member lists its non-passive auras.

Staged copy (`keystone-rows.txt`): holder -> prep buffs (0.07 s) -> consumables after 31.1 s -> ready after 66.2 s ->
ready check, 5/5 ready -> countdown -> insert. At the insert all five had Battle Shout, Mark of the Wild, Skyfury,
Void-Touched (rune) and a flask; four had Hearty Well Fed 1233713; Kukokarn had none (below).

## Skyfury 462854

Not removed. `bots stats` listed only stat/damage aura types and Skyfury is SPELL_AURA_MASTERY (318), so i1903w's "gone
from every member" was the read. In this run all five carry 462854 at the insert and Viadok/Tretrarreis still carry it in
the pulls after (`bots stats` now lists every non-passive aura). The buffs stage took 31 s because the healer drank first
(staged at 14% mana; its casts are held while it sits below its ready line).

## Eating

- `BotRotationMgrDsl` holds rotation casts out of combat while `BotConsumables::EatingBeforeTick` (a sit aura with a
  periodic trigger that has not ticked: the dish's Become Well Fed 1219179 at 10 s). In the staged copy no rotation cast
  stood an eating member (`prep-consumables-stands.txt`).
- Kukokarn was stood 0.6 s into its dish by Acid Rain 378597 (`stand`, site `other`): the Healing Rain pulse's script cast.
  The dish was spent, so its carried-dish test no longer counted it. Fixed after the copy: `NoteCastPrepared` keeps the seat
  for a cast the bot did not pick (site Other) out of combat while `EatingBeforeTick`. Not re-run (one staged copy).

## Talents (Arms Warrior-Arms#4, Restoration Shaman-Restoration#3)

| spell | before | now |
|---|---|---|
| Sweeping Strikes 260708 (Arms baseline) | unscripted: one stack, its ChainTargets +1 added nothing to single-target abilities (base 0) | cast grants effect 3's 12 stacks; core counts the primary target before a ChainTargets modifier; extra target at 75%; one stack per multi-target ability (MS, OP, Slam, HS, Execute, Rend, VR, IV) |
| Broad Strokes 1261049 | dummy | Colossus Smash grants 6 Sweeping Strikes stacks |
| Collateral Damage 334779 | dummy | multi-target Sweeping Strikes hit grants 334783; Cleave/Whirlwind spends it |
| Opportunist 444774 | dummy | Tactician reset grants 456120; Overpower spends it (65% of reference Overpowers carried it) |
| Show No Mercy 444771 | Executioner 445584's crit chance/damage effects always on | on only with the talent (the reference has it: unchanged for this build) |
| Culling Cyclone 444778 | dummy | Bladestorm strike +20% / targets |
| Death Drive 444770 | dummy | heals 15% of Sudden Death Execute damage |
| Relentless Pursuit 444776 | dummy | Charge: 446044 +70% speed; removes impairments, 458386 lockout |
| Battlefield Commander 424742 e5 | dummy | Battle Shout +3% attack power on the warrior |
| Seasoned Soldier 279423 e0 | dummy | auto-attack crits +10% rage (Unit.cpp rage reward) |
| Deep Wounds 262115 (0.21) | | rolling works (this run's trash ticks 2.0k -> 12.3k); i1903q set our trash ticks against the reference's boss ticks (ref min 2,312, median 10,466) |
| Earthen Harmony 382020 | dummy | Earth Shield heals 379/204290 +0..150% by the target's missing health (full at 50%) |
| Whirling Elements 445024 (Water) | Air and Earth motes only | Whirling Water 453407 too; next Healing Wave heals an ally in the rain at 50% |
| Ascendance (Restoration) 114052 | script bound to removed effects (12.0 Restorative Mists redistribution) | Healing Wave heals effect 13's extra ally at effect 14's 50% |
| Elemental Resistance 462368 | proc aura with no spell | Healing Stream heals apply 462568 |
| Spouting Spirits 462383 | dummy | 462384 heal at the Spirit Link Totem drop after effect 1's seconds |
| Impale, Barbaric Training, White Water, Massacre, Deadly Focus, Bloodletting e0/e2, Tactical Edge, Dreadnaught, Unhinged, Imminent Demise, Reap the Storm, Overwhelming Blades, Unrelenting Onslaught, Violent Euphoria, Master of Warfare, Surging Totem, Amplification Core, Totemic Rebound, Lively Totems, Deluge, Torrent, Living Stream, Tidewaters, Coalescing Water, Primal Catalyst, Earthsurge (resto), Splitstream | read | handled: spell modifiers on the right class masks, the 332 override, or the existing scripts the audit names |

## Boot errors (warrior/shaman scripts)

Before (`boot-errors-before.txt`): 16 lines - Intimidating Shout, Sweeping Strikes 18765/35429, Avatar, Ascendance
(Restoration), Maelstrom Weapon stormweaver, Chain Lightning crash lightning, Sundering molten thunder, Fresh Meat
bloodthirst, Ice Strike, Rend 394062/394063 improved whirlwind. After: none (`boot.check`, 6/6 PASS).

## Per-hit math (`perhit_math.py`, `perhit-math.txt`)

Our post-AP hit / reference unmitigated, normalised to the reference attack power (4657), times this slice's terms:
Mortal Strike 0.87 -> 0.89, Overpower 0.75 -> 0.87, Heroic Strike 0.67 -> 0.69, Bladestorm 0.93 -> 1.05 (two targets per
strike), Execute 0.97 -> 1.00. The reference's unmitigated includes target-side modifiers (Colossus Smash), ours does not.

## Still open

- Heroic Strike 0.69 and Mortal Strike 0.89 after normalisation: the target-side Colossus Smash share is not separated.
- Ancestral Awakening 382309: no heal spell in the client data by name; needs the reference's healing events.
- Leeching Strikes (SPELL_AURA_MOD_LEECH has no core handler), Fearless, Bloodletting's label-6712 crit only vs Rend
  targets (applied unconditionally), Spiritwalker's Grace e7, Capacitor Totem e0, Imbuement Mastery, Oversized Totems
  (label modifiers on totem spells), the PvP-modifier passives, the four covenant passives (out of scope).
- The ChainTargets base change (Spell.cpp `SelectImplicitChainTargets`) is shared: any single-target effect with a
  ChainTargets modifier now gains its target (retail semantics); other classes' such modifiers are unmeasured.
- The Acid Rain seat fix and the new talent scripts are unmeasured in a fight (the combined five-spec run measures them).
