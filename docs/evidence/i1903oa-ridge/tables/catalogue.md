# What ends or prevents a root, by class and race

Client data of build 71586 (`client-data.txt`, written by `readers/catalogue.py`; `wowdb2 spell ID`). Glacial Tomb 1241464: Mechanic 7 (root), school Frost, no dispel type, not "unaffected by invulnerability".
"Purges" is SPELL_ATTR1_IMMUNITY_PURGES_EFFECT: the immunity also removes a root that stands. "Logs" are the five +20 logs' tomb waves (23 waves, `readers/ends.py`): the cast and a tomb that ended unbroken in the same moment.
"Controller" is the row's use in `BotRootOrders`.

| class | spell | condition | client data | logs | our server | controller |
|---|---|---|---|---|---|---|
| Paladin | Blessing of Freedom 1044 | none | immune to root and snare, purges | 4 of 4 casts | yes | first; another member before the paladin |
| Paladin | ... on another member also frees the paladin | Unbound Freedom 305394 | talent text | 758 s of 24953478: three tombs within 0.1 s | yes (`spell_pal_unbound_freedom`) | first of all |
| Paladin | Divine Shield 642 | no Forbearance 25771 | immune to all schools, purges | 3.6 s; 7.4 s | yes | as the strike comes (4.5 s), nothing else left |
| Paladin | Blessing of Spellwarding 204018 | talent | immune to magic schools, does not purge | not cast | prevents only | not used |
| Paladin | Blessing of Protection 1022 | none | physical school only | - | does not end a Frost root | not used |
| Monk | Tiger's Lust 116841 | talent | text: removes all roots and snares | 5.3 s; 8.6 s | yes (`spell_monk_tigers_lust`) | others and itself |
| Monk | Chi Torpedo 115008 | talent | immune to root for 1.1 s, does not purge | not cast | prevents only | not used |
| Monk | Swift Art 450622 (Roll) | talent | snares only | - | - | not used |
| Shaman | Spirit Walk 58875 | talent | triggers 58876, immune to root, purges | 5.8 s | yes | own |
| Shaman | Wind Rush Totem 192077 with Jet Stream 462817 | talent | text: "now removes snares" | no tomb ended | snares only: right | not used |
| Shaman | Gust of Wind 192063 | talent | text and effects name no root | not cast | - | not used |
| Death Knight | Wraith Walk 212552 | talent | triggers 212654, immune to root, purges; any action cancels it | not cast | yes | only out of a strike, not for a tank |
| Death Knight | Death Charge 444010 | Rider of the Apocalypse | text: breaks free of movement impairment | not in the parties | **no script** | not used |
| Death Knight | Death's Advance 48265 | none | forced movement and knockback only | - | - | not used |
| Demon Hunter | Vengeful Retreat 198793 | talent | text: snares; 232709 immune to snare | not in the parties | snares only: right | not used |
| Demon Hunter | Metamorphosis 191427 | none | the landing's 201453 is immune to all schools for a moment | not in the parties | not checked | not used |
| Druid | Cat 768, Bear 5487, Travel 783, Moonkin 24858 | none | text: frees from movement impairing effects | 12 member-waves of Guardians, no form cast | yes (`Unit::RemoveAurasByShapeShift`) | own, not for a tank |
| Druid | Stampeding Roar 77764, Wild Charge 102401 | talent | text and effects name no root | - | - | not used |
| Druid | Incarnation 102558, Berserk 50334 | talent | immunity set 2071; text: loss of control | - | **set 2071 is not in `creature_immunities`** | not used |
| Evoker | Deep Breath 357210, Breath of Eons 403631, Dream Flight 359816 | class; talents | text: removes roots; immunity set 2360 | not in the parties | **set 2360 is not in `creature_immunities`** | not used |
| Evoker | Rescue 370665 | talent | text: clears it from both | not in the parties | **no script** | not used |
| Evoker | Emerald Communion 370960 | talent | immune to root and snare | not in the parties | yes by data | as the strike comes |
| Evoker | Hover 358267, Unravel 368432 | - | name no root | - | - | not used |
| Hunter | Disengage 781 | Posthaste 109215 | text: frees from all movement impairing effects | not in the parties | yes (`spell_hun_posthaste`) | only out of a strike |
| Hunter | Master's Call 53271 | specialization, a pet | 54216 immune to root, purges | not in the parties | yes by data | others and itself |
| Hunter | Aspect of the Turtle 186265 | none | mechanics 9 and 26 only | - | - | not used |
| Mage | Blink 1953 | not replaced by Shimmer | immune to root and stun, purges | none: every logged mage has Shimmer | yes | only out of a strike |
| Mage | Shimmer 212653 | talent | names no bond, has no immunity | cast at 5.1 to 10.1 s, no tomb ended | right | not used |
| Mage | Ice Block 45438 | no Hypothermia 41425 | immune to all schools, purges | not cast | yes | as the strike comes |
| Mage | Ice Cold 414658 | talent | damage reduction only | - | right | not used |
| Priest | Phantasm 108942 (Fade) | talent | text: "removes all snare effects" | no tomb ended | snares only: right | not used |
| Priest | Dispersion 47585 | Shadow | immune to root and snare | not in the parties | yes by data | as the strike comes |
| Priest | Ultimate Penitence 421453 | Discipline | immune to root | not in the parties | not checked | not used |
| Rogue | Vanish 1856 | none | text: "Also breaks movement impairing effects" | 0.4 s, its tomb took no damage | **did not; corrected** (`spell_rog_vanish`) | while more than two prisons are left |
| Rogue | Cloak of Shadows 31224 | none | triggers 35729, immune to all schools, purges | 1.0 s; 2.5 s | yes | while more than two prisons are left |
| Rogue | Shadowstep 36554, Sprint | - | name no root | no tomb ended | - | not used |
| Warrior | Bladestorm 227847, 446035 for a Slayer | talent | immunity set 1733 (root, snare, stun, ...), purges | 7 casts, 7 tombs ended with them | yes | own, first choice; kept for a prison due within 8 s |
| Warrior | Charge 100 | Relentless Pursuit 444776, not within 30 s (458386) | text: removes all movement impairing effects | 837 s of 23320902: 1.6 s, the tomb ended at 37% | **ended it after the charge, which the root refused; corrected** (`spell_warr_charge`) | own, second choice |
| Warrior | Avatar 107574, Ravager 228920 | talent | name no root | - | right | not used |
| Warlock | Demonic Circle: Teleport 48020 | Soulburn 385899 or Soul-Etched Circles 428911 | 387633: immune to snares and roots | not cast at a wave | 48020 alone: snares only, right; 387633 not checked | not used: it needs a circle placed before |
| Gnome | Escape Artist 20589 | race | text: any immobilization | not in the parties | yes (`spell_gen_remove_impairing_auras`) | own |
| Night Elf | Shadowmeld 58984 | race | names no root | - | right | not used |
