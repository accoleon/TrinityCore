# Challenge mode time lost per death (client 12.x build 70961, reverse-engineered)

Source: the decrypted in-memory `Wow.exe` image in the Ghidra project `$RUNTIME_ROOT/re/gproj`
(program `wow-inworld.exe`, base `0x140000000`), the same image as `weekly-rewards-packets.md` and
`encounter-timeline-packets.md`. Headless scripts: `$RUNTIME_ROOT/re/scripts` (`FindStr`, `RipRef`, `Disasm`, `Decomp`).

## Result

`C_ChallengeMode.GetDeathCount()` returns `deathCount, timeLost` with

    timeLost = deathCount * (effect 0 amount of aura 206151 Challenger's Burden on the player)

and, when the player has no such aura, `deathCount * ` the spell's effect 0 base points from the client's spell data
(`SpellEffect` 304769: `SPELL_AURA_DUMMY`, `EffectBasePoints` 5). Neither SMSG_CHALLENGE_MODE_START nor
SMSG_CHALLENGE_MODE_UPDATE_DEATH_COUNT carries a per-death time, and no world state, update field or KeystoneAffix row
is read: a server that sends no Challenger's Burden shows 5 s per death at every level.

The aura's points reach the client only when its `AuraDataInfo` carries `Points` (`AFLAG_SCALABLE`). Spell 206151 has
`SPELL_ATTR8_AURA_POINTS_ON_CLIENT` (Attributes[8] = 0x1020) and `SPELL_ATTR3_ALLOW_AURA_WHILE_DEAD`
(Attributes[3] = 0x04110000), so TrinityCore sends the amount and the aura survives the player's own death. An aura
sent without points reads 0 (the reader returns 0 for an index past the points vector).

## Path

| address | what |
|---|---|
| `0x14401e2c0` | the string `GetDeathCount`, referenced only by `lea r8` (no pointer table) at `0x140c1c1ff`, `0x140c1c63b` and the registration `0x140c27be4` |
| `0x140c27bd5`..`0x140c27bef` | the `C_ChallengeMode` table builder: `lea r9, 0x140c1c0e0` (the function), `lea r8, 0x14401e2c0` (the name), `call 0x1407b9f30` (register one Lua function) |
| `0x140c1c0e0` | `GetDeathCount`. Reads the death count from `0x146c1558c` (the death count; the same global is the first return value). When the dword `0x146c15570` is 0 it skips the time computation (jump to `0x140c1c638`); that branch was not followed further |
| `0x140c1c145` | `call 0x141ec13d0`: the active player object (or null) |
| `0x140c1c14f`..`0x140c1c191` | walks the player's aura array: count at `+0x5f8`, base at `+0x5f0`, 0x128-byte entries, spell ID at entry `+0xe8`; stops on `0x32547` (206151) |
| `0x140c1c333` | aura found: `call 0x1420bf9d0(entry, 0)` - entry `+0x00` is the points vector (float*), `+0x08` its size; returns `(int)points[0]`, 0 when the vector is shorter, clamped at +-2e9 |
| `0x140c1c193`..`0x140c1c1eb` | no aura: `call 0x141e43130` with spell 206151 (`r9d`), effect 0, returning the effect's float base value from the client's spell data |
| `0x140c1c1f0`..`0x140c1c1f5` | `cvttss2si` of the float (no-aura path), then `imul eax, [0x146c1558c]`: per-death seconds times the death count |
| `0x140c1c1fc`..`0x140c1c217` | stores the product and calls `0x14054fd50` with the function name (not decoded; most likely the Lua return/secret-value path) |

## Server side

`ChallengeModeRun::ApplyBurden` (`src/server/game/MythicPlus/ChallengeModeRun.cpp`) gives every player of the run
Challenger's Burden with effect 0 only (effect 2, `SPELL_AURA_MOD_THREAT` -40, and the periodic and dummy effects 1, 3-5
belong to retired affixes) and base amount `GetDeathPenaltySeconds()`: `MythicPlus.DeathPenaltyFinalAffix` (15) when the
run carries the season's final affix (147 Xal'atath's Guile), else `MythicPlus.DeathPenalty` (5). The run applies it at
the start and when a player enters during the run, and removes it on leaving the instance and on a reset; the aura is
not saved (`SPELL_ATTR0_CU_AURA_CANNOT_BE_SAVED`, `SpellMgr::LoadSpellInfoCustomAttributes`).
