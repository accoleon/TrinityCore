/*
 * This file is part of the TrinityCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

// This is where scripts' loading functions should be declared:

// ==================== Spells Scripts ======================= //
void AddSC_archaeology_spell_scripts();
// item 448 slice B: skyriding (stefalwow @ 33d5265bc037), no-op unless Skyriding.Enable
void AddSC_advanced_flying_spell_scripts();

// ==================== Zandalar: The MOTHERLODE!! (Map 1594) === //
// Roadmap item 358: ported from third-party-cores/stefalwow @ 33d5265bc037.
void AddSC_custom_instance_motherlode();
void AddSC_custom_boss_crowd_pummeler();
void AddSC_custom_boss_azerokk();
void AddSC_custom_boss_rixxa_fluxflame();
void AddSC_custom_boss_mogul_razdunk();
void AddSC_custom_zone_the_motherlode();

// ==================== Delves (item 427, stefalwow @ 33d5265bc037) === //
void AddSC_delve_system();
void AddSC_instance_atal_aman_delve();
void AddSC_instance_shadow_enclave_delve();
void AddSC_instance_telogrus_rift();
void AddSC_delve_commands();

// ==================== Perks Program (item 449, stefalwow @ 33d5265bc037) === //
void AddSC_npc_perks_program_vendor();

// The name of this function should match:
// void Add${NameOfDirectory}Scripts()
void AddCustomScripts()
{
    AddSC_archaeology_spell_scripts();
    AddSC_advanced_flying_spell_scripts();

    // The MOTHERLODE!! (Map 1594)
    AddSC_custom_instance_motherlode();
    AddSC_custom_boss_crowd_pummeler();
    AddSC_custom_boss_azerokk();
    AddSC_custom_boss_rixxa_fluxflame();
    AddSC_custom_boss_mogul_razdunk();
    AddSC_custom_zone_the_motherlode();

    // Delves
    AddSC_delve_system();
    AddSC_instance_atal_aman_delve();
    AddSC_instance_shadow_enclave_delve();
    AddSC_instance_telogrus_rift();
    AddSC_delve_commands();

    // Perks Program
    AddSC_npc_perks_program_vendor();
}
