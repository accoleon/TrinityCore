# Item 705 run 11 - Duskhaven arrival scene: probe only (second head not ported)

Client: Mabel (guid 33, Worgen druid, slice copy of the template: L4, rewarded through 14280, NOT 14159/14222).
Staging: `.go xyz -1818.4 2294.25 42.21 654` typed in the client (GM setup only).

Read back (`arrival-view.test`, `arrival-units.test`; wth logs in the archive, RAW-WINDOWS in item705-last-stand):
- `GetZoneText()` = Gilneas, subzone Duskhaven, `UnitPosition` map 654 (-1818.4, 2294.3).
- `C_UnitAuras.GetPlayerAuraBySpellID(68630)` and `(68631)` = nil: no Curse of the Worgen / stun applied.
- `C_NamePlate.GetNamePlates()` with friendly-NPC plates on: 0 units drawn.
- `saveall` + `character_aura` for guid 33 at the arrival point: 59073, 132334, 404468. 59073 = aura 261
  PHASE, phase 170 (SpellEffect 52505), from spell_area 59073 area 4714 quest_start 14099 (status 66)
  quest_end 14159 (status 43): this character is in phase 170 at Duskhaven, which drops the default phase
  169 that Genn's static spawn (guid 99275105, PhaseId 0, PhaseGroup 0) lives in.

Hypothesis for the live Mabel (not proven here): her live quest state left 14159 unrewarded (GM-staged to
14222), so 59073 phase 170 followed her to Duskhaven and hid PhaseId-0 Genn. A player who came through the
real route has 14159 rewarded and no 59073. Not tested: a client character with the real 14222-reward
state (needs either a 28 min client playthrough or a staging line the brief does not list).

Not done: the RoleplayCore npc_krennan_aranas_36331 / npc_king_genn_36332 port, the spawns and creature_text.
Typing into the client chat after the first command was unreliable (keys went to the bindings: the
spellbook/bags opened), so the `.debug phase` read failed.
