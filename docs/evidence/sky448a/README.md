# item 448 slice A - stefalwow skyriding CORE port (sky448a)

Source: `third-party-cores/stefalwow` @ 33d5265bc0 (read-only). Everything new is gated by the existing
`Skyriding.Enable` (CONFIG_SKYRIDING_ENABLE); clearing paths (drive capability 0, Dynamic Flight removal) are
always allowed so state set while the feature was on stays removable.

## Already present before this slice (phase 1, item 233) - not re-ported
- DriveCapability / DriveCapabilityTier DB2 structs, load infos, stores, hotfix selects, boot row-count log.
- hotfixes migration `2026_10_11_01_hotfixes_skyriding_drive_capability_tables.sql` (= stefalwow
  `sql/custom/hotfixes/SkyRiding/Tables.sql`, CREATE IF NOT EXISTS, empty - base DB2 files carry the data).
- `SPELL_ATTR0_CU_AURA_CANNOT_BE_SAVED` (SpellInfo.h:168) and its SpellAuras.cpp:1193 check (upstream TC).
- `UnitData::DriveCapabilityID` / `GlideEventSpeedDivisor` update fields, MOVEMENTFLAG_CAN_DRIVE/DRIVING_FORWARD,
  the opcode numbers (only the handler table entries were STATUS_UNHANDLED).

## Files ported
- `Server/Packets/MovementPackets.{h,cpp}` - MoveAddImpulse, MoveAddImpulseAck, MoveUpdateAddImpulse,
  MoveSetCanDrive, MoveUnsetCanDrive, MoveSetCanDriveAck, MoveStartDriveForward.
- `Server/Protocol/Opcodes.cpp` - CMSG_MOVE_ADD_IMPULSE_ACK / CMSG_MOVE_SET_CAN_DRIVE_ACK /
  CMSG_MOVE_START_DRIVE_FORWARD handled (STATUS_LOGGEDIN); SMSG_MOVE_ADD_IMPULSE / _UPDATE_ADD_IMPULSE /
  _SET_CAN_DRIVE / _UNSET_CAN_DRIVE STATUS_NEVER (sendable).
- `Server/WorldSession.h`, `Handlers/MovementHandler.cpp` - the three handlers (AddImpulseAck rebroadcasts
  SMSG_MOVE_UPDATE_ADD_IMPULSE; uses ValidateAndGetUnitBeingMoved instead of stefalwow's ASSERT on m_unitMovedByMe).
- `Entities/Unit/Unit.{h,cpp}` - APIs below; UpdateAdvFlyingSpeed gains `force`; banking/pitching rates sent
  in radians (DB2 holds degrees; stefalwow cites retail sniffs 1.5708=90deg); SetFlightCapabilityID sets
  GlideEventSpeedDivisor=1.0.
- `Entities/Player/Player.{h,cpp}` - APIs below; enum DragonRidingSpells; velocity-scaled vigor regen in
  Player::Regenerate; login hook in SendInitialPacketsAfterAddToMap (Dynamic Flight -> vigor>=3 + 372771).
- `Spells/Auras/SpellAuraEffects.cpp` (HandleAuraMounted) - SetDriveCapabilityID(mountCapability->DriveCapabilityID)
  on mount, SetDriveCapabilityID(0, true) on dismount. Nothing else from stefalwow's HandleMount.
- `Spells/SpellMgr.cpp` - 404464/404468/372773 marked AURA_CANNOT_BE_SAVED (stefalwow SpellMgr.cpp:3368).
- `sql/updates/characters/master/2026_10_12_01_characters_skyriding_unsaved_auras.sql`.

## API surface added
```cpp
// Unit
void UpdateAdvFlyingSpeed(AdvFlyingRateTypeSingle speedType, bool clientUpdate, bool force = false);
void UpdateAdvFlyingSpeed(AdvFlyingRateTypeRange speedType, bool clientUpdate, bool force = false);
void SendAdvFlyingSpeedBurst();                      // all 13 FlightCapability params, forced
void SendAddImpulse(Position const& direction);      // SMSG_MOVE_ADD_IMPULSE to the mover only; no-op if disabled
int32 GetDriveCapabilityID() const;
void SetDriveCapabilityID(int32 driveCapabilityId, bool clientUpdate); // non-zero ignored if disabled
float GetAdvFlyingVelocity() const;                  // |(forwardVelocity, upVelocity)| from movementInfo.advFlying
// Player
void AddMoveImpulse(Position direction);             // SMSG_MOVE_ADD_IMPULSE broadcast to set (self incl.)
void UpdateDynamicFlight(bool apply = false);        // add/remove aura 406095 SPELL_DYNAMIC_FLIGHT
int32 GetMaxVigor() const;                           // GetMaxPower(POWER_ALTERNATE_MOUNT) - NOT in stefalwow, convenience
enum DragonRidingSpells { SPELL_DYNAMIC_FLIGHT = 406095, SPELL_DRAGONRIDER_ENERGY = 372771, SPELL_SKYRIDING_VIGOR = 372773 };
```
(`SPELL_VIGOR` clashed with boss_ymiron_the_fallen_king.cpp, hence SPELL_SKYRIDING_VIGOR.)

## Migration ids
- characters `2026_10_12_01_characters_skyriding_unsaved_auras.sql` (allocated with `wow-sql-migration next`;
  `check` verdict: ok). No world migration: stefalwow world SkyRiding.sql is only spell_script_names (slice B).
  stefalwow's `DELETE FROM character_spell WHERE spell IN (404464,404468)` deliberately not ported.

## Boot check (slice config Skyriding.Enable = 1, binary 62c25565c75a+ = HEAD 78dda7eabd sources)
```
$ tools/observe/observe sky448a logs --grep 'Skyriding stores|skyriding_unsaved_auras|Loaded SpellInfo custom attributes' --match tail
>> Applying update "2026_10_12_01_characters_skyriding_unsaved_auras.sql" 'A15F8F7'...
>> Skyriding stores: DriveCapability 17 rows, DriveCapabilityTier 48 rows, FlightCapability 20 rows
>> Loaded SpellInfo custom attributes in 332 ms
$ tools/observe/observe sky448a db "SELECT name, state FROM updates WHERE name LIKE '%skyriding%'"
2026_10_12_01_characters_skyriding_unsaved_auras.sql	RELEASED
$ grep -ciE "drive_capability|skyriding|404464|404468|372773|406095" logs/worldserver/DBErrors.log
0
$ tools/observe/observe sky448a console 'server info'
Online players: 2 (max: 2)   Server uptime: 15 Seconds.
```
hotfixes `drive_capability`/`drive_capability_tier` have 0 rows (by design - the DB2 files supply 17/48).

## NOTES for slice B (spell_advanced_flying.cpp + HandleMount)
- Script entry points -> core API (stefalwow scripts/Custom/Spells/spell_advanced_flying.cpp):
  - surge forward / skyward ascent / whirling surge / lightning rush (lines ~78, 168, 251): `Unit::SendAddImpulse(direction)`.
  - launch boost (~217): `Player::AddMoveImpulse(Position(dx,dy,dz))`.
  - spell_switch_flight 436854 (~122/134): `Player::UpdateDynamicFlight(false/true)`.
  - spell_af_static_charge / energy auras (~286, ~423): `Unit::GetAdvFlyingVelocity()` + FlightCapability
    `VigorRegenMaxVelCoefficient`; spell_dragonrider_energy (~322/331) adds/removes `SPELL_DRAGONRIDER_ENERGY`.
  - Evoker custom fix (Custom_Evoker_Spell_Fixes.cpp:653) also uses AddMoveImpulse - out of scope.
- NOT ported (slice B, stefalwow SpellAuraEffects.cpp HandleAuraMounted ~2839-2907): riding-skill
  SetCanFly/SetCanAdvFly/SetCanDoubleJump/SetFlightCapabilityID(1), the `SendAdvFlyingSpeedBurst()` call after
  SET_CAN_ADV_FLY, dropping a non-406095 ModSpellAuraID, `UpdateDynamicFlight(true)`, casting Vigor 372773, the
  dismount cleanup (RemoveAura 372773, UpdateDynamicFlight(false), SetCanAdvFly/DoubleJump(false)), and the
  `MiscValue 32158 / MiscValueB 229` dragon-mount UpdateDynamicFlight hook.
- spell_script_names rows (stefalwow sql/custom/world/Spells/SkyRiding.sql) are all slice B.
- To verify on a client: the radians conversion of banking/pitching rates changes what phase 1 sent (degrees)
  - confirm the glide still turns sanely. The login hook adds 372771 with no script yet (inert until slice B).
- Stubbed: nothing; GetMaxVigor is an addition (stefalwow has none).
