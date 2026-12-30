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

// Silvermoon
void AddSC_silvermoon_city_midnight();

// Prey unlock quests
void AddSC_quel_thalas_prey_unlock();

// Voidstorm
void AddSC_zone_voidstorm();
void AddSC_zone_voidstorm_two_tons_of_metal_and_holy_fire();

// Zul'Aman
void AddSC_zone_zulaman_midnight();

// Quel'Danas
void AddSC_quel_danas_intro();

// Coiled Isle
void AddSC_coiled_isle_prey();
void AddSC_coiled_isle_prey_tomb();

// Harandar
void AddSC_harandar_chapter_1_of_caves_and_cradles();
void AddSC_harandar_colors_born_anew();
void AddSC_harandar_grudge_pit();
void AddSC_harandar_into_the_lightbloom();
void AddSC_harandar_ritual_of_severing();
void AddSC_harandar_skyglass_scavenging();
void AddSC_harandar_stroke_of_storms();
void AddSC_harandar_the_foundation_of_aln();
void AddSC_harandar_the_frenzied_march();
void AddSC_harandar_trials();

// Murder Row
void AddSC_boss_kystia_manaheart();
void AddSC_instance_murder_row();

// Den of Nalorakk
void AddSC_boss_the_hoardmonger();
void AddSC_boss_sentinel_of_winter();
void AddSC_boss_nalorakk_loa_of_war();
void AddSC_instance_den_of_nalorakk();
void AddSC_den_of_nalorakk();
void AddSC_boss_the_venomous_abyss();
void AddSC_instance_the_venomous_abyss();

// Arator's Journey
void AddSC_quel_thalas_arators_journey();

// Prey
void AddSC_quel_thalas_prey_hunt();
void AddSC_quel_thalas_prey_targets();
void AddSC_quel_thalas_prey_difficulties();

// The name of this function should match:
// void Add${NameOfDirectory}Scripts()
void AddQuelThalasScripts()
{
    // Silvermoon
    AddSC_silvermoon_city_midnight();

    // Arator's Journey
    AddSC_quel_thalas_arators_journey();

    // Prey unlock quests
    AddSC_quel_thalas_prey_unlock();

    // Voidstorm
    AddSC_zone_voidstorm();
    AddSC_zone_voidstorm_two_tons_of_metal_and_holy_fire();

    // Zul'Aman
    AddSC_zone_zulaman_midnight();

    // Quel'Danas
    AddSC_quel_danas_intro();

    // Coiled Isle
    AddSC_coiled_isle_prey();
    AddSC_coiled_isle_prey_tomb();

    // Harandar
    AddSC_harandar_chapter_1_of_caves_and_cradles();
    AddSC_harandar_colors_born_anew();
    AddSC_harandar_grudge_pit();
    AddSC_harandar_into_the_lightbloom();
    AddSC_harandar_ritual_of_severing();
    AddSC_harandar_skyglass_scavenging();
    AddSC_harandar_stroke_of_storms();
    AddSC_harandar_the_foundation_of_aln();
    AddSC_harandar_the_frenzied_march();
    AddSC_harandar_trials();

    // Murder Row
    AddSC_boss_kystia_manaheart();
    AddSC_instance_murder_row();

    // Den of Nalorakk
    AddSC_boss_the_hoardmonger();
    AddSC_boss_sentinel_of_winter();
    AddSC_boss_nalorakk_loa_of_war();
    AddSC_instance_den_of_nalorakk();
    AddSC_den_of_nalorakk();

    // The Venomous Abyss
    AddSC_boss_the_venomous_abyss();
    AddSC_instance_the_venomous_abyss();

    // Prey
    AddSC_quel_thalas_prey_hunt();
    AddSC_quel_thalas_prey_targets();
    AddSC_quel_thalas_prey_difficulties();
}
