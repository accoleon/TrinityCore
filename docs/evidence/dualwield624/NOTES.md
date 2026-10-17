# Item 624 - forbidden skill 118 / core-driven dual wield (slice-dw624)

## Change
- Player.cpp `_addSpell`: the dependent-skill `SetSkill` only runs when `sDB2Manager.GetSkillRaceClassInfo(skill, race, class)` exists.
- Player.h: `bool CanTitanGrip() const` getter (overload next to `CanTitanGrip(Item const*)`).
- BotGearMgr: `CanDualWield` = `bot->CanDualWield()` (hunter: Survival 255 only, so a ranged hunter wants no melee off hand); `CanTitanGrip` = core flag. `EnsureOffHandAbility` + SetCanDualWield/SetCanTitanGrip deleted. `TryEquipUpgrades` never replaces an off hand that is the ItemChildEquipment child of the equipped main hand (druid Fangs/Claws; in the `blockedBy2H` lambda).
- Migration `sql/updates/characters/master/2026_10_16_05_characters_drop_forbidden_dual_wield_skill.sql` (class 1, 10 rows; class 6 value=1,max=1).

## Numbers (accept.check, 4/4 PASS)
- Unfixed binary + pre-migration rows: `forbidden skill 118` = 3 in the first minute (repro).
- After migration + fix, repeated restarts (every bot logs out/in): `forbidden skill 118` = 0; class 1/10 skill-118 rows = 0.
- Rows kept: hunters 15, rogues 16, DH 3 (class 3/4/12 = 34, unchanged), shaman 3; DK 8 (legit scaling rows).
- `rg "SetCanDualWield|SetCanTitanGrip|CLASS_MONK|specId == 72" BotGearMgr.cpp` -> empty. `wow-sql-migration check` verdict ok; updates row present.

## Flag table (temporary log of `Player::CanDualWield()/CanTitanGrip()` per bot, removed again)
| bot | class/spec | lvl | dw | tg |
|---|---|---|---|---|
| Rayna | warrior Fury 72 | 10 | true | false |
| Furybot/Garth/Haiden | Fury 72 | 43/15/21 | true | true |
| Alden/Keltis/Jeremiah | Arms 71 | 12-52 | false | false |
| Trailbot/Kuthbert | Prot 73 | 40/44 | false | false |
| Dallin/Taelan/Doreen | rogue Outlaw 260 | 10-20 | true | false |
| Daldor/Shank | rogue Assassination 259 | 16-17 | true | false |
| Thanfer | rogue Subtlety 261 | 10 | true | false |
| Alissandre | hunter BM 253 | 24 | true | false |
| Hagen | hunter MM 254 | 23 | true | false |
| Havoctest | DH Havoc 577 | 60 | true | false |
| Tess/Adewey/Airleas | monk Windwalker 269 | 21/10/12 | true | false |
| Nolen | monk Mistweaver 270 | 27 | false | false |
| Gautwin | shaman Enhancement 263 | 10 | true | false |
| Kelvar | shaman Elemental 262 | 12 | false | false |
| Prudence | druid Feral 103 | 22 | false | false |
| Bevin/Peril/Lumin/Chana | DK pre-spec (1455) | 8-9 | false | false |
| Everard/Sparky | mage Frost/Arcane, Hadrian/Tesla paladin | | false | false |
Surprises (findings, not forced): hunters of every spec get dw=true (incl. BM/MM; BotGearMgr keeps them off the melee off hand). Feral druid false, as expected (Fangs/Claws is a child item).
NOT observed: Brewmaster 268 (no such bot in the roster), Fury at 9, Frost DK (DKs in the roster are level 8-10 without a chosen spec), Balance/Resto druid, Blood/Unholy DK, level-1 rogue/DH (Havoc lvl 60 only).

## Off-hand criterion - NOT proven
Rayna (Fury 10) was given a Worn Shortsword in the bag: the surplus sweep sold it, the starter shield in slot 16 stayed (shield outscores a level-1 sword; not a dual-wield failure). A Brewmaster / empty-offhand run could not be completed (see crash below). Non-Survival hunters (Alissandre, Hagen) have no off-hand item in slot 16.

## Pre-existing crash found (not from this change)
Whenever a bot is `bots logout`-ed (parked) and then `bots login`-ed again in the same worldserver run, the worldserver dies at the next BotMgr::Update (SIGBUS, `BotMgr::Update+275`, `cmpb $0,0x59(%rbp)`: a non-canonical Player* taken from `session->GetPlayer()` in the `_botSessions` loop), and because the roster stays enabled it crash-loops at every boot until the roster row is disabled (`UPDATE character_bot_roster SET enabled=0`). Seen with Rayna + Adewey (twice). Plain first-time `bots login` of a never-logged-out bot is fine. Needs its own item.
Also: console commands during a 45-bot pool time out (8 s); `Bot.AutoLogin.Min/Max` slice conf was set back to 10.

## Left
- Acceptance rows for the off hand (Brewmaster >=10, Fury 10 holding a 1H in slot 16), Fury 9 / Brewmaster / Frost DK flags: give a better 1H weapon (not the level-1 sword) to a fresh (never logged-out) bot, use `bots gear <bot>`.
- Live check after promote: `forbidden skill 118` count 0; class 1/10 skill-118 rows 0.
