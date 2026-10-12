# item 233 phase 1 - skyriding (slice sky233)

## Code
- DriveCapability + DriveCapabilityTier DB2 stores/loaders/hotfix selects (ported from RoleplayCore; field layout == DB2Metadata.h DriveCapabilityMeta(17)/TierMeta(5), build 12.1.0.69933).
- Migration: sql/updates/hotfixes/master/2026_10_11_01_hotfixes_skyriding_drive_capability_tables.sql (CREATE TABLE IF NOT EXISTS drive_capability / drive_capability_tier); `wow-sql-migration check` verdict ok; applied row read back from hotfixes.updates.
- `Skyriding.Enable` (default 0) in World.cpp config table + worldserver.conf.dist. 0 => `AddAura(404468)` in Player::_LoadAuras unchanged; 1 => skipped, and `Player::UpdateFlightStyleAura()` (called from Player::UpdateArea) forces 404468 only where `Player::IsAdvancedFlyableArea()` is false.
- Area gate `IsAdvancedFlyableArea()`: AreaTable.MountFlags has AllowFlyingMounts AND a MountCapability row with FlightCapabilityID (record present in sFlightCapabilityStore) is valid for the map (ReqMapID -1/map) and area. Client data analysis: MountCapability 462 (FlightCapability 1, mod aura 406095, needs spell 376777) has PlayerCondition 96927 = NOT aura 404468 AND ModifierTree 189504 (level within ContentTuning 2856 = level>=10). So the only server-side switch that stops the client from picking the skyriding capability is the forced 404468 aura. AreaTable.MountFlags does not discriminate Khaz Algar (51/54 areas = 15) from Eastern Kingdoms (1050/1071 = 15).

## Boot log
`>> Skyriding stores: DriveCapability 17 rows, DriveCapabilityTier 48 rows, FlightCapability 20 rows` (Server.log, sky233); `>> Initialized 376 DB2 data stores`.
