# Item 517 - Evoker friendly-target heals landing on the caster (slice heal517)

## Setup (controlled, Stormwind -8833,622 map 0, out of combat)
- Slice conf: Bot.AutoLogin.Min/Max = 0. `.bots login Kath|Levelbot|Furybot|Botwarrior`, `.bots goal <b> none`,
  `.bots teleport <b> stormwind`, `.bots spec Kath preservation`, `.bots rotation Kath preservation`.
  Kath = Evoker L10 (guid 3; the template has no Zenet - guid 152 is Dervis L10).
- Temporary console command (removed, not committed) `.bots tmp517 group A B C D` (Group::Create + AddMember),
  `.bots tmp517 hp <name> <pct>` (SetHealth), `.bots tmp517 power <name>` (SetFullPower on every power: mana 1000, essence 5).
  Kath was kept at 100 % HP; Furybot/Levelbot set to 30/50/70/78/79 %.
- Temporary log lines (all tagged TMP517, removed): ladder cast site (resolved target + every member's hp/dist/LOS),
  Unit::HealBySpell for 361509/361195/355916 (healer, target, hostile, heal, effective), spell_evoker.cpp
  Living Flame hit, VE launch, 396557 hit (+GetExplTargetUnit), Emerald Blossom AT remove + FilterTargets before/after.

## Classification per heal
### 361195 Verdant Embrace heal - cause (c)+(b-like): core falls back to the caster's SELECTION; a bot never selects. FIXED bot-side.
Before the fix (resolver correct, heal on self):
  TMP517 cast bot=Kath hp=100 spell=360995 line=27 resolved=Furybot resolvedHp=43 castTarget=Furybot castTargetHp=43
  TMP517 VE launch caster=Kath hit=Furybot expl=Furybot
  TMP517 VE trigger 396557 caster=Kath hit=Kath expl=null origCaster=Kath
  TMP517 heal spell=361195 healer=Kath target=Kath targetIsHealer=true hostile=false heal=4088 effective=0 targetHp=100
Mechanism: 373514 (JUMP_DEST, implicit 148 dest-only) -> Spell::InitExplicitTargets (Spell.cpp:631-638) strips the unit target
because the spell's explicit mask has no unit; Spell::EffectJumpDest (SpellEffects.cpp:~981) builds JumpArrivalCastArgs
without a Target, so 396557 is cast with no explicit target and spell_evo_verdant_embrace_trigger_heal (spell_evoker.cpp:~753)
casts 361195 at GetExplTargetUnit() = null; 361195 (TARGET_UNIT_TARGET_ALLY) then takes the Player caster's selection
(Spell.cpp:645-650), else self. A player selects the ally it heals; a bot's selection was never set.
Tried and failed: core one-liner `arrivalCast.Target = m_targets.GetUnitTargetGUID();` in EffectJumpDest - no effect
(`VE trigger 396557 ... expl=null` again), because the unit target was already stripped. Reverted; NO core commit.
Fix (commit c0ad9dc3ee, BotRotationMgr.cpp RunDslLadder, next to SetInFront): `bot->SetSelection(castTarget)` when the cast
target is a friendly player other than the bot. After the fix:
  TMP517 cast bot=Kath hp=100 spell=360995 line=27 resolved=Furybot resolvedHp=43 castTarget=Furybot castTargetHp=43
  TMP517 VE trigger 396557 caster=Kath hit=Kath expl=null origCaster=Kath
  TMP517 heal spell=361195 healer=Kath target=Furybot targetIsHealer=false hostile=false heal=4088 effective=4088 targetHp=79
Upstream note for the main session (no pr branch made): the core bug is real for players too - a mouseover/@focus VE heals the
current selection, not the VE target. A proper core fix must carry the original unit target through the jump
(InitExplicitTargets drops it), e.g. keep it in JumpArrivalCastArgs from the 360995 script; not done here.

### 361509 Living Flame heal - NOT a defect in the controlled setup: cause (a) in 492 (bot was the lowest / alone in range).
  TMP517 cast bot=Kath hp=100 spell=361469 line=33 resolved=Furybot resolvedHp=65 castTarget=Furybot castTargetHp=65
  TMP517 LF hit caster=Kath hit=Furybot expl=Furybot assist=true
  TMP517 heal spell=361509 healer=Kath target=Furybot targetIsHealer=false hostile=false heal=2717 effective=2717 targetHp=96
  TMP517 heal spell=361509 healer=Kath target=Levelbot targetIsHealer=false hostile=false heal=2730 effective=2730 targetHp=97
FindLowestFriendOrSelf returns a member whenever one is strictly lower and within 45 yd + LOS (every member line showed
los=true). 492's self-only landings fit (a) (3 wipes, Zenet died); NOT re-proven in a dungeon (see "left").

### 355916 Emerald Blossom heal - NOT a defect: correct core behaviour.
With Kath 13 yd from the party, the AT is placed on the resolved target and heals party members:
  TMP517 cast bot=Kath hp=100 spell=355913 line=31 resolved=Furybot resolvedHp=78 ... [Furybot hp=78 ... dist=12.3 los=true]
  TMP517 EB at remove caster=Kath atPos=X: -8833.808 Y: 621.3581 Z: 93.79622 O: 4.2334547
  TMP517 EB filter caster=Kath before: Furybot Levelbot Botwarrior Officer Jaxon Stephanie Turner Stormwind City Patroller
  TMP517 EB filter after: Furybot Levelbot Botwarrior
  TMP517 heal spell=355916 healer=Kath target=Furybot targetIsHealer=false hostile=false heal=767 effective=767 targetHp=87
  TMP517 heal spell=355916 healer=Kath target=Levelbot targetIsHealer=false hostile=false heal=762 effective=762 targetHp=86
0 heal lines with hostile=true. 492's "hostile Stockade Riflemen" are faction 35 (friendly to all) NPCs:
  world.creature_template: 46406 Stockade Rifleman 35 / 46408 Injured Stockade Rifleman 35
TARGET_UNIT_DEST_AREA_ALLY takes any friendly unit, and SelectRandomInjuredTargets(…, true) ranks an INJURED NPC above a
full-HP player (Spell.cpp:9514). "amount 0" = effective heal 0 (overheal on full-HP targets), not a failed heal.

## Side findings (not this item)
- Item 515: the Echo rung's `power(19) >= 2` gate passed with essence 1 and the core refused it:
  `rotation spell 364343 REFUSED by the core: SPELL_FAILED_NO_POWER ... (ladder line 23) power 0 984/1000 power2 19 1/5 cost { 19:2 0:19 }`
  -> the gate does not read Essence as the core does (power2 1/5). Check `power(19)` in BotRotationMgr.
- Ladder order: with Essence available and the lowest member <= 75 %, Echo (line 23) wins every tick, so Verdant Embrace
  (line 27) and Emerald Blossom (line 31) only run when Echo is refused/gated out. Not a targeting defect; a tuning matter.

## Boot after removing instrumentation (binary c0ad9dc3ee62, == commit)
- `tools/observe/observe heal517 logs --grep 'has no heal rung' --match count` -> 0; Bots.log `grep -c` -> 0
- segfaults 0, RestartCount 0; `Bot rotation manager loaded ... 91 DSL ladder(s) of 1775 rule(s) and 0 refused`

## Left
- The realistic fight (Stockade 12 / open-world pull) with the fix was NOT run (time cap). It should confirm 361509 self-landings
  coincide with the bot being lowest (resolvedHp == bot hp line), and VE landing on others in combat.
- Upstream core fix for VE (carry the unit target through the jump) - main session decides.

Raw window: see RAW-WINDOWS.md.
