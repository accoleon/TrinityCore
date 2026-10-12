# item 448 slice D - patch-review fixes 1-5 + re-check (sky448d)

Branch `slice/sky448d` from `slice/sky448c` (282f850d37). Commits: 658d673c29 (fixes 1-5), 8f6cba7f2b
(Steady rider gets no Dynamic Flight - found by this re-check). Slice-only config: `Skyriding.Enable = 1`,
`Logger.spells.skyriding=2,Server`, `Appender.Opcode` + `Logger.network.opcode=1,Opcode`. Test character
Chana (guid 1) set offline in the slice DB: level 90, Stormwind -8831.31 555.59 95.42, spells
34090/368896/372610, skill 762 300. Bots Furybot, Trailbot.

## Fixes
1. `MovementHandler.cpp` HandleMoveAddImpulseAck: returns unless Skyriding.Enable; mover must be
   `_player->GetUnitBeingMoved()` with `Status.guid == mover->GetGUID()` (was `forStatusAck=true`, which
   resolves any unit's guid), and `ValidateMovementInfo` must pass before the
   SMSG_MOVE_UPDATE_ADD_IMPULSE broadcast. HandleMoveStartDriveForward ignored unless Enable.
2. `SpellAuraEffects.cpp` HandleAuraMounted apply=false: skyriding teardown only under
   `AURA_EFFECT_HANDLE_REAL`. The apply block runs under `CHANGE_AMOUNT_MASK` (REAL|CHANGE_AMOUNT) and is
   idempotent (HasAura guards), so a ChangeAmount re-apply keeps the state.
3. `spell_advanced_flying.cpp`: `IsBotUnit()` early return in spell_dragonriding::OnPeriodic,
   spell_af_static_charge::OnPeriodic, spell_dragonrider_energy (1 s update), spell_af_energy OnPeriodic +
   OnApply, SendFacingImpulse (Whirling Surge / Launch Boost / Lightning Rush ticks) and both choice-node
   swap OnApply hooks.
4. `Player.cpp` SendInitialPacketsAfterAddToMap: vigor>=3 clamp + 372771 only while
   `GetSession()->PlayerLoading()` (HandlePlayerLogin clears m_playerLoading after this call; a worldport
   ack does not set it), and 372771 only when missing.
5. `SpellMgr.cpp`: 404464/404468 off the CANNOT_BE_SAVED list (372773 kept); the upstream 404468
   CANNOT_BE_SAVED spell fix applies only with Enable=0. `adv_flying_check::CheckFlying` keeps a saved
   choice (404464 = Skyriding; 404468 alone = Steady), defaults to 404464 only when neither is present or
   on the first Switch Flight Style grant, then calls `Player::UpdateFlightStyleAura`, which keeps a chosen
   Steady (switcher without 404464) in skyriding areas and still drops the area-forced one.
   `2026_10_12_01_characters_skyriding_unsaved_auras.sql` edited in place to delete 372773 only (never
   applied on live/bots). `wow-sql-migration check`: `verdict: ok` (drift warning = this edit; the slice's
   updater re-ran it: `>> Reapplying update "2026_10_12_01_characters_skyriding_unsaved_auras.sql" 'A15F8F7' -> 'BACBCBF' (it changed)...`).
6. (8f6cba7f2b) `Player::UpdateDynamicFlight(true)` returns while 404468 is on - HandleAuraMounted's
   dragon-mount branch (MiscValue 32158/229) gave a Steady rider 406095 + SET_CAN_ADV_FLY.

## Re-check (ON arm)
Boot: 0 DBErrors lines matching skyrid|404464|404468|372773|406095; 0 Segmentation/ASSERT/Crash in Server.log.

Boot 1 (658d673c29) - first login, no saved style -> default:
```
skyriding flight-style Chana: saved skyriding false steady false -> skyriding true steady false
```
character_aura after saveall: `132334 404464 433547` (404464 now saved; 372773 not).

Vigor regen (mounted, grounded): `observe wait --grep 'skyriding regen-energize'` matched after 42 s:
```
skyriding regen-energize Chana: pos -8831.31 555.59 95.42 o 0.000 pitch 0.000 vigor 1/3 advVel 0.00 vigorAura true cache true mflags 0x224080800000
```
Take-off + Surge Forward:
```
skyriding impulse-ascent Chana: pos -8831.31 555.59 95.42 ... vigor 1/3 advVel 0.00
skyriding sample Chana: pos -8793.81 555.59 155.68 ... advVel 19.95
skyriding impulse-facing Chana: pos -8762.31 555.59 157.62 ... vigor 1/3 advVel 14.32
skyriding impulse dir 30.00 0.00 0.00
skyriding sample Chana: pos -8733.39 555.59 156.47 ... advVel 42.70
```
Opcode.log: `SMSG_MOVE_ADD_IMPULSE` 2, `CMSG_MOVE_ADD_IMPULSE_ACK` 2 (each followed by
`Unprocessed tail data (read stop at 71 from 122) Opcode [CMSG_MOVE_ADD_IMPULSE_ACK ...]` - the ack
packet reader is 51 bytes short of the 12.x layout; pre-existing, not from this slice).

Fix 2 (water): `.tele MirrorLake` then `.go xyz -9380 450 46` mounted - samples before/after read
`vigorAura true cache true` (`vigor 2/3`, pos -9380.00 450.00 45.83) and the client kept the drake; a
second regen-energize then fired (`vigor 2/3` at -9360.13 441.32). Whether the capability amount actually
changed there (liquid status -> UpdateMountCapability -> ChangeAmount) was not observable (no probe);
the later swim did a real removal (client CMSG_CANCEL_MOUNT_AURA for the cast). **Fix 2 is verified by
code only.**

Flight style persists: `/cast Switch Flight Style` -> saveall -> character_aura `404468 423624`;
`/logout`, character list, enter world:
```
skyriding flight-style Chana: saved skyriding false steady true -> skyriding false steady true
```
character_aura after saveall: `132334 404468 423624`. Same line again after the boot-2 restart + relogin.

Fix 4 (far teleport does not refill vigor): mounted with 406095, `.tele Ratchet` (SMSG_NEW_WORLD 1):
```
before: skyriding sample Chana: pos -9380.00 450.00 45.83 ... vigor 0/3 ... vigorAura true cache true
after:  skyriding sample Chana: pos -956.66 -3754.71 5.33 o 0.997 ... vigor 0/3 ... vigorAura true cache true
```
(the old code clamped to 3 on every SendInitialPacketsAfterAddToMap).

Boot 2 (8f6cba7f2b) - Steady rider remount: character_aura after mount `86461 132334 368896 404468 423624`
(no 406095/372771/433547); opcodes after the mount CMSG_CAST_SPELL: SET_CAN_FLY 1, no SET_CAN_ADV_FLY.
Switch back to Skyriding + remount: `132334 368896 372771 404464 406095 423624 433547`; take-off +
Surge Forward: `skyriding impulse dir 16.29 25.19 0.00`, advVel 14.12 -> 42.70, SMSG_MOVE_ADD_IMPULSE 2.

Bots (both boots): `skyriding skip-bot Furybot: adv_flying_check`, `skyriding skip-bot Trailbot: adv_flying_check`;
`skyriding [a-z-]+ (Furybot|Trailbot)` = those 2 lines only (no sample/regen/impulse); character_aura for
the bots among 404464/404468/372773/372771/406095/433547/423624 = empty.

## Not verified
- Fix 1's rejection path (spoofed guid) - no second client; the legit path still produces the impulse.
- Fix 2 by code only (above). Fix 3's periodic guards were not exercised (no bot mounted a dragon).
- Regen-energize on boot 2 (only 2 regen-ticks while airborne); boot 1 shows it.
