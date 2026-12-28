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

#include "BotOutputModel.h"
#include "BotEventLog.h"
#include "BotPlanMemo.h"
#include "BotTalentMgr.h"
#include "DB2Stores.h"
#include "DatabaseEnv.h"
#include "Log.h"
#include "Player.h"
#include <algorithm>
#include <mutex>

namespace
{
    /// The player's average item level, read once in one planning.
    double ItemLevelOf(Player const* player)
    {
        struct ItemLevel;
        return BotPlanMemo::Of<ItemLevel>(player, 0, [player]() -> double { return player->GetAverageItemLevel(); });
    }
}

namespace BotOutputModel
{
    double Row::RateAt(double x) const
    {
        return std::max(0.0, A + B * std::clamp(x, std::min(XMin, XMax), std::max(XMin, XMax)));
    }

    void Table::Clear()
    {
        _rows.clear();
        std::fill(std::begin(_presence), std::end(_presence), 1.0);
    }

    void Table::Add(Row row, Role role)
    {
        _rows.push_back({ std::move(row), role });
    }

    void Table::SetPresence(Role role, double presence)
    {
        if (role < Role::Count)
            _presence[size_t(role)] = presence;
    }

    double Table::Presence(Role role) const
    {
        return role < Role::Count ? _presence[size_t(role)] : 1.0;
    }

    Projection Table::Project(uint32 spec, std::string const& build, Role role, double ilvl, double primary) const
    {
        Projection out;
        Row const* specRow = nullptr;
        Row const* buildRow = nullptr;
        for (Entry const& entry : _rows)
        {
            if (entry.Fit.Spec != spec)
                continue;
            if (entry.Fit.Build == "*")
                specRow = &entry.Fit;
            else if (!build.empty() && entry.Fit.Build == build)
                buildRow = &entry.Fit;
        }
        if (Row const* const row = buildRow ? buildRow : specRow)
        {
            out.X = row->Primary ? primary : ilvl;
            out.Rate = row->RateAt(out.X);
            // Outside the build row's own range (often one item level) the spec row's slope carries it, within the spec
            // row's range.
            if (buildRow && specRow && buildRow->Primary == specRow->Primary)
            {
                double const inBuild = std::clamp(out.X, std::min(buildRow->XMin, buildRow->XMax), std::max(buildRow->XMin, buildRow->XMax));
                double const inSpec = std::clamp(out.X, std::min(specRow->XMin, specRow->XMax), std::max(specRow->XMin, specRow->XMax));
                if (inSpec != inBuild)
                    out.Rate = std::max(0.0, buildRow->A + buildRow->B * inBuild + specRow->B * (inSpec - inBuild));
            }
            out.Spread = row->Spread;
            out.Fit = *row;
            out.HasRow = true;
            // A build row whose pulls logged no mana takes the spec-wide row's.
            if (buildRow && specRow && out.Fit.ManaSpentPerSec < 0.0)
            {
                out.Fit.ManaSpentPerSec = specRow->ManaSpentPerSec;
                out.Fit.ManaPerHeal = specRow->ManaPerHeal;
                out.Fit.ManaRegenPerSec = specRow->ManaRegenPerSec;
                out.Fit.ManaStart = specRow->ManaStart;
            }
            out.Source = buildRow ? "build" : "spec";
            return out;
        }
        // No row for the spec: the median of its role's spec-wide rows at the bot's x.
        std::vector<std::pair<double, double>> rates;
        for (Entry const& entry : _rows)
            if (entry.SpecRole == role && entry.Fit.Build == "*")
                rates.emplace_back(entry.Fit.RateAt(entry.Fit.Primary ? primary : ilvl), entry.Fit.Spread);
        if (rates.empty())
            return out;
        std::sort(rates.begin(), rates.end());
        std::pair<double, double> const& mid = rates[rates.size() / 2];
        out.X = ilvl;
        out.Rate = mid.first;
        out.Spread = mid.second;
        out.Source = "role";
        return out;
    }

    double ManaShareOverHorizon(Row const& row, double manaNow, double horizonSec)
    {
        if (horizonSec <= 0.0 || row.ManaSpentPerSec <= 0.0)
            return 1.0;
        double const regen = std::max(0.0, row.ManaRegenPerSec);
        double const net = row.ManaSpentPerSec - regen;
        if (net <= 0.0)
            return 1.0;
        double const drySec = std::max(0.0, manaNow) / net;
        if (drySec >= horizonSec)
            return 1.0;
        // After it runs dry the healer casts only what its regeneration pays for.
        double const dryShare = std::clamp(regen / row.ManaSpentPerSec, 0.0, 1.0);
        return (drySec + (horizonSec - drySec) * dryShare) / horizonSec;
    }

    RiteLoad LoadOfRites(std::vector<float> events, double horizonSec, double dotSec, uint32 maxStacks)
    {
        RiteLoad load;
        if (horizonSec <= 0.0)
            return load;
        std::sort(events.begin(), events.end());
        uint32 const steps = uint32(std::clamp(horizonSec, 0.0, 600.0));
        uint32 stacks = 0;
        double until = 0.0;
        std::size_t next = 0;
        double sum = 0.0;
        for (uint32 i = 0; i < steps; ++i)
        {
            double const t = double(i);
            while (next < events.size() && events[next] < t + 1.0)
            {
                if (events[next] < 0.0f)
                {
                    ++next;
                    continue;
                }
                if (events[next] >= until)
                    stacks = 0;
                stacks = std::min(stacks + 1, std::max(maxStacks, 1u));
                until = events[next] + dotSec;
                ++load.Events;
                ++next;
            }
            if (t >= until)
                stacks = 0;
            load.MaxStacks = std::max(load.MaxStacks, stacks);
            sum += stacks;
        }
        load.MeanStacks = steps ? sum / double(steps) : 0.0;
        return load;
    }

    Store* Store::instance()
    {
        static Store store;
        return &store;
    }

    Role Store::RoleOf(uint32 spec)
    {
        ChrSpecializationEntry const* const entry = sChrSpecializationStore.LookupEntry(spec);
        if (!entry)
            return Role::Damage;
        switch (entry->GetRole())
        {
            case ChrSpecializationRole::Tank: return Role::Tank;
            case ChrSpecializationRole::Healer: return Role::Healer;
            default: return Role::Damage;
        }
    }

    Role Store::RoleOf(Player const* bot)
    {
        return RoleOf(uint32(bot->GetPrimarySpecialization()));
    }

    std::string Store::BuildKeyOf(Player const* bot)
    {
        return sBotTalentMgr->BuildKey(bot);
    }

    namespace
    {
        Role RoleNamed(std::string const& name)
        {
            return name == "tank" ? Role::Tank : name == "healer" ? Role::Healer : name == "dps" ? Role::Damage : Role::Count;
        }

        double NullableDouble(Field const& field)
        {
            return field.IsNull() ? -1.0 : field.GetDouble();
        }

        std::size_t LoadRows(Table& table, char const* sql, bool healing)
        {
            std::size_t count = 0;
            if (QueryResult result = CharacterDatabase.Query(sql))
            {
                do
                {
                    Field* const fields = result->Fetch();
                    Row row;
                    row.Spec = fields[0].GetUInt32();
                    row.Build = fields[1].GetString();
                    row.Primary = fields[2].GetString() == "primary";
                    row.A = fields[3].GetDouble();
                    row.B = fields[4].GetDouble();
                    row.XMin = fields[5].GetDouble();
                    row.XMax = fields[6].GetDouble();
                    row.N = fields[7].GetUInt32();
                    row.Pulls = fields[8].GetUInt32();
                    row.Spread = fields[9].GetDouble();
                    if (healing)
                    {
                        row.Overheal = fields[10].GetDouble();
                        row.ManaSpentPerSec = NullableDouble(fields[11]);
                        row.ManaPerHeal = NullableDouble(fields[12]);
                        row.ManaRegenPerSec = NullableDouble(fields[13]);
                        row.ManaStart = NullableDouble(fields[14]);
                    }
                    Role const role = Store::RoleOf(row.Spec);
                    table.Add(std::move(row), role);
                    ++count;
                } while (result->NextRow());
            }
            return count;
        }

        void LoadPresence(Table& table, char const* sql)
        {
            if (QueryResult result = CharacterDatabase.Query(sql))
            {
                do
                {
                    Field* const fields = result->Fetch();
                    table.SetPresence(RoleNamed(fields[0].GetString()), fields[1].GetDouble());
                } while (result->NextRow());
            }
        }
    }

    void Store::Load()
    {
        Table damage;
        Table healing;
        std::map<uint32, RiteRow> rites;
        std::size_t const damageRows = LoadRows(damage, "SELECT spec, build_key, x_kind, coef_a, coef_b, x_min, x_max, n, pulls, spread "
            "FROM bot_dps_model", false);
        LoadPresence(damage, "SELECT role, presence FROM bot_dps_model_role");
        std::size_t const healingRows = LoadRows(healing, "SELECT spec, build_key, x_kind, coef_a, coef_b, x_min, x_max, n, pulls, spread, "
            "overheal_share, mana_spent_ps, mana_per_heal, mana_regen_ps, mana_start FROM bot_heal_model", true);
        LoadPresence(healing, "SELECT role, presence FROM bot_heal_model_role");
        if (QueryResult result = CharacterDatabase.Query("SELECT spell, per_stack_dps, burst, dot_s, players, pulls FROM bot_rite_model"))
        {
            do
            {
                Field* const fields = result->Fetch();
                RiteRow row;
                row.Spell = fields[0].GetUInt32();
                row.PerStackPerSec = fields[1].GetDouble();
                row.Burst = fields[2].GetDouble();
                row.DotSec = fields[3].GetDouble();
                row.Players = fields[4].GetDouble();
                row.Pulls = fields[5].GetUInt32();
                rites[row.Spell] = row;
            } while (result->NextRow());
        }
        std::size_t const riteRows = rites.size();
        {
            std::unique_lock<std::shared_mutex> lock(_lock);
            _damage = std::move(damage);
            _healing = std::move(healing);
            _rites = std::move(rites);
        }
        TC_LOG_INFO("server.loading", "Bot output model: loaded {} damage rows (bot_dps_model), {} healing rows (bot_heal_model), {} rite rows (bot_rite_model)",
            damageRows, healingRows, riteRows);
        BotEvent("Debug", "startup", "output_model_load").By("framework").UInt("damage_rows", uint32(damageRows))
            .UInt("healing_rows", uint32(healingRows)).UInt("rite_rows", uint32(riteRows)).Emit();
    }

    Projection Store::Damage(Player const* bot) const
    {
        uint32 const spec = uint32(bot->GetPrimarySpecialization());
        std::string const build = BuildKeyOf(bot);
        double const ilvl = ItemLevelOf(bot);
        double const primary = bot->GetStat(bot->GetPrimaryStat());
        std::shared_lock<std::shared_mutex> lock(_lock);
        return _damage.Project(spec, build, RoleOf(spec), ilvl, primary);
    }

    Projection Store::Healing(Player const* bot) const
    {
        uint32 const spec = uint32(bot->GetPrimarySpecialization());
        std::string const build = BuildKeyOf(bot);
        double const ilvl = ItemLevelOf(bot);
        double const primary = bot->GetStat(bot->GetPrimaryStat());
        std::shared_lock<std::shared_mutex> lock(_lock);
        return _healing.Project(spec, build, RoleOf(spec), ilvl, primary);
    }

    double Store::DamagePresence(Player const* bot) const
    {
        std::shared_lock<std::shared_mutex> lock(_lock);
        return _damage.Presence(RoleOf(bot));
    }

    bool Store::Rite(uint32 spell, RiteRow& out) const
    {
        std::shared_lock<std::shared_mutex> lock(_lock);
        auto const itr = _rites.find(spell);
        if (itr == _rites.end())
            return false;
        out = itr->second;
        return true;
    }

    std::size_t Store::DamageRows() const
    {
        std::shared_lock<std::shared_mutex> lock(_lock);
        return _damage.Size();
    }

    std::size_t Store::HealingRows() const
    {
        std::shared_lock<std::shared_mutex> lock(_lock);
        return _healing.Size();
    }

    std::size_t Store::RiteRows() const
    {
        std::shared_lock<std::shared_mutex> lock(_lock);
        return _rites.size();
    }
}
