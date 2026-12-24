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

#include "ScriptMgr.h"
#include "Containers.h"
#include "Creature.h"
#include "Group.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "QuestDef.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include <unordered_set>

enum HunterAtHeart
{
    NPC_HUNTING_SKILL              = 97441,
    NPC_APPRENTICE_LEVEL_UP        = 97354,
    NPC_JOURNEYMAN_LEVEL_UP        = 99935,
    NPC_EXPERT_LEVEL_UP            = 99936,

    SPELL_APPRENTICE_LEVEL_UP      = 196761,
    SPELL_JOURNEYMAN_LEVEL_UP      = 192396,
    SPELL_EXPERT_LEVEL_UP          = 195713
};

// 40216 - A Hunter at Heart
// Each "Hunting Skill" counter follows the level objective it belongs to; a full counter gives that level's credit
// through the level's credit spell.
class quest_a_hunter_at_heart : public QuestScript
{
public:
    quest_a_hunter_at_heart() : QuestScript("quest_a_hunter_at_heart") { }

    void OnQuestObjectiveChange(Player* player, Quest const* quest, QuestObjective const& objective, int32 oldAmount, int32 newAmount) override
    {
        if (objective.Type != QUEST_OBJECTIVE_MONSTER || objective.ObjectID != NPC_HUNTING_SKILL
            || newAmount <= oldAmount || newAmount < objective.Amount)
            return;

        QuestObjectives const& objectives = quest->GetObjectives();
        for (std::size_t i = 1; i < objectives.size(); ++i)
        {
            if (objectives[i].ID != objective.ID)
                continue;

            QuestObjective const& level = objectives[i - 1];
            if (player->IsQuestObjectiveComplete(quest->GetQuestId(), level.ID))
                return;

            // The nested credit updates another objective entry's statuses; the caller's loop over the counter's
            // entry adds and removes none.
            uint32 spellId = 0;
            switch (level.ObjectID)
            {
                case NPC_APPRENTICE_LEVEL_UP: spellId = SPELL_APPRENTICE_LEVEL_UP; break;
                case NPC_JOURNEYMAN_LEVEL_UP: spellId = SPELL_JOURNEYMAN_LEVEL_UP; break;
                case NPC_EXPERT_LEVEL_UP:     spellId = SPELL_EXPERT_LEVEL_UP; break;
                default: return;
            }

            if (player->CastSpell(player, spellId, true) != SPELL_CAST_OK)
                player->KilledMonsterCredit(level.ObjectID);
            return;
        }
    }
};

// 196679, 196680, 212840, 192535 - Hunting Skill credit
// 196761, 192396, 195713 - level up credit
// The credit effect counts its base points (at least 1) for the player it hits. A creature's cast (on its death)
// counts them for every player who tapped it and their group members near it.
class spell_hunting_skill_credit : public SpellScript
{
    static void Credit(Player* player, uint32 creditEntry, int32 points)
    {
        for (int32 i = 0; i < std::max(points, 1); ++i)
            player->KilledMonsterCredit(creditEntry);
    }

    void HandleCredit(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);
        // A creature's cast is credited once, in HandleTapList
        if (GetCaster()->IsPlayer())
            if (Player* player = GetHitPlayer())
                Credit(player, GetEffectInfo().MiscValue, GetEffectValue());
    }

    void HandleTapList()
    {
        Creature* caster = GetCaster()->ToCreature();
        if (!caster)
            return;

        std::unordered_set<Player*> players;
        for (ObjectGuid const& guid : caster->GetTapList())
        {
            Player* tapper = ObjectAccessor::GetPlayer(*caster, guid);
            if (!tapper)
                continue;

            players.insert(tapper);
            if (Group const* group = tapper->GetGroup())
                for (GroupReference const& itr : group->GetMembers())
                    players.insert(itr.GetSource());
        }

        for (Player* player : players)
        {
            if (!player->IsAtGroupRewardDistance(caster) || (!player->IsAlive() && player->GetCorpse()))
                continue;

            for (SpellEffectInfo const& effect : GetSpellInfo()->GetEffects())
                if (effect.IsEffect(SPELL_EFFECT_KILL_CREDIT2))
                    Credit(player, effect.MiscValue, effect.CalcValue(caster));
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_hunting_skill_credit::HandleCredit, EFFECT_ALL, SPELL_EFFECT_KILL_CREDIT2);
        AfterCast += SpellCastFn(spell_hunting_skill_credit::HandleTapList);
    }
};

void AddSC_zone_highmountain()
{
    new quest_a_hunter_at_heart();
    RegisterSpellScript(spell_hunting_skill_credit);
}
