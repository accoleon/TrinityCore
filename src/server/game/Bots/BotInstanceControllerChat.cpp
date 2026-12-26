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

// The instance controller's leader and chat view (`BotInstanceController::UpdateChat`).

#include "BotInstanceController.h"
#include "BotEventLog.h"
#include "BotLfgMgr.h"
#include "BotMgr.h"
#include "BotRotationMgr.h"
#include "ChatPackets.h"
#include "CreatureData.h"
#include "Group.h"
#include "GroupMgr.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "SharedDefines.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include <algorithm>

namespace
{
    /// How often the leaders and the humans of the runs' groups are checked.
    constexpr uint32 BOT_CHAT_CHECK_MS = 1000;
    /// How long an item whose order carries no deadline of its own waits for its line.
    constexpr uint32 BOT_CHAT_ITEM_MS = 4000;
    /// How long an announcement waits for its line.
    constexpr uint32 BOT_CHAT_NOTICE_MS = 8000;

    std::string SpellName(uint32 spell)
    {
        SpellInfo const* const info = spell ? sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE) : nullptr;
        return info ? std::string((*info->SpellName)[LOCALE_enUS]) : std::string();
    }

    std::string CreatureName(uint32 entry)
    {
        CreatureTemplate const* const info = entry ? sObjectMgr->GetCreatureTemplate(entry) : nullptr;
        return info ? info->Name : std::string();
    }

    /// The refusal or miss that handed an order on, in the words a player uses.
    char const* ReasonWords(BotOrder::Reason why)
    {
        using BotOrder::Reason;
        switch (why)
        {
            case Reason::Cooldown:          return "on cooldown";
            case Reason::Range:             return "out of range";
            case Reason::LineOfSight:       return "no line of sight";
            case Reason::Direction:         return "facing away";
            case Reason::Stunned:           return "stunned";
            case Reason::Silenced:          return "silenced";
            case Reason::Pacified:          return "pacified";
            case Reason::Dead:              return "dead";
            case Reason::Resource:          return "no resource";
            case Reason::NotKnown:          return "lacks it";
            case Reason::Busy:              return "busy";
            case Reason::Deadline:          return "too late";
            case Reason::Sated:             return "sated";
            case Reason::Interference:      return "cannot target it";
            case Reason::NotCasting:
            case Reason::NotInterruptible:
            case Reason::Immune:
            case Reason::DiminishImmune:
            case Reason::Miss:              return "missed";
            default:                        return "could not";
        }
    }

    std::string Capital(char const* word)
    {
        std::string out(word ? word : "");
        if (!out.empty() && out[0] >= 'a' && out[0] <= 'z')
            out[0] = char(out[0] - 'a' + 'A');
        return out;
    }

    /// The topic of a kick: the cast and its caster ("Icebound Flames (Scrollsage Iku)").
    std::string KickTopic(BotOrder::Order const& order)
    {
        std::string topic = SpellName(order.Spell);
        std::string const caster = CreatureName(order.TargetEntry);
        if (!caster.empty())
            topic += topic.empty() ? caster : " (" + caster + ")";
        return topic;
    }

    /// The line label of an order's kind (and, for a tank or tactic order, its role).
    std::string LabelOf(BotOrder::Order const& order)
    {
        using BotOrder::OrderKind;
        switch (order.Kind)
        {
            case OrderKind::Kick:           return "Kick";
            case OrderKind::Tactic:         return Capital(BotOrder::VerbName(order.Tactic.Verb));
            case OrderKind::GroupCooldown:  return "Cooldown";
            case OrderKind::External:       return "External";
            case OrderKind::Dispel:         return "Dispel";
            case OrderKind::Soak:           return "Soak";
            case OrderKind::WalkOut:        return "Walk out";
            case OrderKind::Stand:          return "Stand";
            case OrderKind::Spread:         return "Spread";
            case OrderKind::Stack:          return "Stack";
            case OrderKind::Target:         return "Target";
            case OrderKind::Tank:           return order.Tank.Role == BotOrder::TankRole::Taunt ? "Taunt" : "Tank";
            case OrderKind::BattleRes:      return "Battle res";
            case OrderKind::Defensive:      return "Defensive";
            case OrderKind::Lust:           return "Lust";
            case OrderKind::Keystone:       return "Key";
            case OrderKind::Boon:           return "Boon";
            case OrderKind::Gate:           return "Gate";
            case OrderKind::PullWalk:       return "Pull walk";
            case OrderKind::Recovery:       return "Recovery";
            case OrderKind::Prep:           return "Prep";
            case OrderKind::Shelter:        return "Shelter";
            case OrderKind::Cross:          return "Cross";
            case OrderKind::Hold:           return "Hold";
            case OrderKind::Pull:           return "Pull";
            case OrderKind::Forces:         return "Enemy forces";
            case OrderKind::PullChain:      return "Pull chain";
            case OrderKind::Passage:        return "Passage";
            case OrderKind::Place:          return "Place";
            case OrderKind::Burst:          return "Burst";
            case OrderKind::Guard:          return "Guard";
            case OrderKind::Blow:           return "Blow";
        }
        return "Order";
    }
}

BotInstanceController::ChatParty const* BotInstanceController::FindChatParty(ObjectGuid group) const
{
    auto const found = _chatParties.find(group);
    return found == _chatParties.end() ? nullptr : &found->second;
}

std::optional<BotOrderChat::Item> BotInstanceController::Describe(BotOrder::Change const& change, uint32 now) const
{
    using BotOrder::OrderKind;
    using BotOrder::OrderState;
    using BotOrder::Reason;

    BotOrderChat::Item item;
    item.Label = LabelOf(change);
    item.Who = change.BotName;
    item.OrderId = change.Id;
    item.Kind = change.Kind;
    item.ExpireMs = now + BOT_CHAT_ITEM_MS;

    // The other member's action that covered the need: a human's landed kick on the same cast is a record on the board.
    if (change.State == OrderState::Cancelled)
    {
        if (change.Why != Reason::Covered && change.Why != Reason::OtherInterrupt)
            return std::nullopt;
        std::string by;
        if (change.Kind == OrderKind::Kick && !change.Kick.CastId.IsEmpty())
            for (BotOrder::Order const& other : _orderBoard.All())
                if (other.Kind == OrderKind::Kick && other.Id != change.Id && other.Kick.CastId == change.Kick.CastId
                    && other.State == OrderState::Landed)
                    by = other.BotName;
        std::string topic;
        switch (change.Kind)
        {
            case OrderKind::Kick:       topic = KickTopic(change); break;
            case OrderKind::External:   topic = change.External.TargetName; break;
            case OrderKind::Dispel:     topic = change.Dispel.TargetName; break;
            case OrderKind::Soak:       topic = SpellName(change.Spell); break;
            case OrderKind::BattleRes:  topic = change.Res.TargetName; break;
            default:                    topic = SpellName(change.Spell); break;
        }
        item.Joiner = "off";
        item.Topic = topic + (by.empty() ? std::string(", covered") : ", " + by + " got it");
        item.Priority = 6;
        return item;
    }
    if (change.State != OrderState::Issued)
        return std::nullopt;

    // A reassigned order names the member it took over from and why ("Vorgufen (2nd; Brorzel on cooldown)").
    std::vector<std::string> notes;
    if (change.Kind == OrderKind::Kick && change.Kick.Ordinal >= 2)
        notes.push_back(BotOrderChat::Ordinal(change.Kick.Ordinal));
    if (change.Replaces)
        if (BotOrder::Order const* const replaced = _orderBoard.Find(change.Replaces); replaced && !replaced->BotName.empty()
            && replaced->Bot != change.Bot)
            notes.push_back(replaced->BotName + " " + ReasonWords(replaced->Why));
    for (std::size_t i = 0; i < notes.size(); ++i)
        item.Who += (i ? "; " : " (") + notes[i] + (i + 1 == notes.size() ? ")" : "");

    switch (change.Kind)
    {
        case OrderKind::Kick:
            item.Joiner = "on";
            item.Topic = KickTopic(change);
            item.Priority = std::clamp<uint8>(change.Kick.Priority, 1, 5);
            if (change.Kick.DeadlineMs)
                item.ExpireMs = change.Kick.DeadlineMs;
            break;
        case OrderKind::Tactic:
            item.Joiner = "on";
            item.Topic = CreatureName(change.TargetEntry);
            item.Priority = 4;
            break;
        case OrderKind::GroupCooldown:
            item.Who += " " + SpellName(change.Spell);
            if (std::string const driver = SpellName(change.Cooldown.DriverSpell); !driver.empty())
            {
                item.Joiner = "for";
                item.Topic = driver;
            }
            item.Priority = 2;
            break;
        case OrderKind::External:
            item.Who += " " + SpellName(change.Spell);
            item.Joiner = "on";
            item.Topic = change.External.TargetName;
            item.Priority = 2;
            break;
        case OrderKind::Dispel:
            item.Joiner = "on";
            item.Topic = change.Dispel.TargetName;
            if (std::string const aura = SpellName(change.Dispel.Aura); !aura.empty())
                item.Topic += " (" + aura + ")";
            item.Priority = 3;
            break;
        case OrderKind::Soak:
            if (change.Soak.Marked)
                item.Who += " (hold still)";
            item.Joiner = "in";
            item.Topic = SpellName(change.Spell);
            item.Priority = 2;
            if (change.Soak.LandMs)
                item.ExpireMs = change.Soak.LandMs;
            break;
        case OrderKind::WalkOut:
            item.Joiner = "from";
            item.Topic = SpellName(change.Spell);
            item.Priority = 2;
            break;
        case OrderKind::Stand:
            item.Joiner = "at";
            item.Topic = change.Position.Role == BotOrder::PositionRole::Pair ? std::string("pair spot")
                : std::string(BotOrder::PositionRoleName(change.Position.Role)) + " spot";
            if (std::string const boss = CreatureName(change.TargetEntry); !boss.empty())
                item.Topic += " (" + boss + ")";
            item.Priority = 8;
            break;
        case OrderKind::Spread:
            item.Joiner = "from";
            item.Topic = SpellName(change.Spell);
            item.Priority = 4;
            break;
        case OrderKind::Stack:
        {
            item.Joiner = "on";
            Player const* const bearer = ObjectAccessor::FindConnectedPlayer(change.Target);
            item.Topic = bearer ? bearer->GetName() : SpellName(change.Spell);
            item.Priority = 4;
            break;
        }
        case OrderKind::Target:
            item.Joiner = change.Pick.Role == BotOrder::TargetRole::Hold ? "off" : "on";
            item.Topic = change.Pick.TargetName;
            if (change.Pick.Role == BotOrder::TargetRole::Add)
                item.Topic += " (add)";
            item.Priority = 7;
            break;
        case OrderKind::Tank:
            switch (change.Tank.Role)
            {
                case BotOrder::TankRole::Taunt:
                    item.Joiner = "on";
                    item.Topic = change.Tank.BossName;
                    if (change.Tank.FromStacks)
                        item.Topic += " at " + std::to_string(change.Tank.FromStacks) + " stacks";
                    break;
                case BotOrder::TankRole::Hold:
                    item.Joiner = "on";
                    item.Topic = change.Tank.BossName;
                    break;
                case BotOrder::TankRole::Soak:
                    item.Joiner = "in";
                    item.Topic = change.Tank.BossName + "'s impact";
                    break;
                case BotOrder::TankRole::Home:
                case BotOrder::TankRole::At:
                    item.Joiner = "at";
                    item.Topic = change.Tank.BossName + "'s spot";
                    break;
            }
            item.Priority = 3;
            break;
        case OrderKind::BattleRes:
            item.Who += " " + SpellName(change.Spell);
            item.Joiner = "on";
            item.Topic = change.Res.TargetName;
            item.Priority = 1;
            break;
        case OrderKind::Defensive:
            item.Who += " " + SpellName(change.Spell);
            if (std::string const driver = SpellName(change.Defense.DriverSpell); !driver.empty())
            {
                item.Joiner = "for";
                item.Topic = driver;
            }
            item.Priority = 3;
            if (change.Defense.DeadlineMs)
                item.ExpireMs = change.Defense.DeadlineMs;
            break;
        case OrderKind::Lust:
            item.Who += " " + SpellName(change.Spell);
            if (std::string const boss = CreatureName(change.TargetEntry); !boss.empty())
            {
                item.Joiner = "on";
                item.Topic = boss;
            }
            item.Priority = 2;
            break;
        case OrderKind::Keystone:
            // The keystone start's own announcements carry it (holder, drinking, key in); a member's order is no line.
            return std::nullopt;
        case OrderKind::Pull:
        case OrderKind::Forces:
        case OrderKind::PullWalk:
        case OrderKind::PullChain:
            // The pull's own announcement carries it.
        case OrderKind::Gate:
            // The party sees the gate's walk and uses.
        case OrderKind::Prep:
            // The run's announcements carry the preparation (a placed object, who the party waits for, the pull).
        case OrderKind::Recovery:
            // The run's own announcements carry the recovery (wipe, run back, regroup, resume); a member's order is no line.
        case OrderKind::Shelter:
            // The hazard's own warning emote carries it.
        case OrderKind::Hold:
            // The party sees the control on the creature.
        case OrderKind::Passage:
        case OrderKind::Place:
            // The party sees the walk.
        case OrderKind::Burst:
        case OrderKind::Guard:
        case OrderKind::Blow:
            // The party sees the casts.
        case OrderKind::Cross:
            // The party sees the walk and the hop.
            return std::nullopt;
        case OrderKind::Boon:
            if (std::string const use = CreatureName(change.TargetEntry); !use.empty())
            {
                item.Joiner = "uses";
                item.Topic = use;
            }
            item.Priority = 4;
            break;
    }
    return item;
}

void BotInstanceController::NoteAnnouncement(ObjectGuid group, std::string label, std::string text, uint8 priority, bool latest)
{
    Lock const lock(*this);
    if (!lock.Owns() || !_chatEnabled || _chatNotices.size() >= 64)
        return;
    BotOrderChat::Item item;
    item.Label = std::move(label);
    item.Who = std::move(text);
    item.Priority = priority;
    item.Notice = true;
    item.Latest = latest;
    item.ExpireMs = getMSTime() + BOT_CHAT_NOTICE_MS;
    _chatNotices.emplace_back(group, std::move(item));
}

void BotInstanceController::RefreshLeaders(InstanceMap* map)
{
    bool human = false;
    for (std::pair<ObjectGuid const, Run> const& run : Runs)
    {
        ObjectGuid const groupGuid = run.first;
        ChatParty& party = _chatParties[groupGuid];
        Group* const group = sGroupMgr->GetGroupByGUID(groupGuid);
        std::vector<Player*> members;
        if (group)
            for (GroupReference const& reference : group->GetMembers())
                if (Player* const member = reference.GetSource())
                    if (member->IsInWorld() && member->GetMap() == map)
                        members.push_back(member);

        std::vector<std::string> humans;
        Player* current = nullptr;
        for (Player* const member : members)
        {
            if (!sBotMgr->IsBotLoggedIn(member->GetGUID()))
                humans.push_back(member->GetName());
            else if (member->GetGUID() == party.Leader)
                current = member;
        }
        bool const humansChanged = humans != party.Humans;
        party.Humans = std::move(humans);
        human = human || !party.Humans.empty();

        if (current && current->IsAlive())
        {
            if (humansChanged)
                BotEvent("Group", "controller", "leader").Bot(current).By("framework").UInt("party", groupGuid.GetCounter())
                    .Str("leader", party.LeaderName).Str("role", party.LeaderRole).Str("why", "humans")
                    .UInt("humans", party.Humans.size()).Str("human", party.Humans.empty() ? "" : party.Humans.front()).Emit();
            continue;
        }

        // A bot tank, else a bot healer, alive on the instance; the lowest guid among equals.
        Player* pick = nullptr;
        char const* role = "";
        for (int tier = 0; tier < 2 && !pick; ++tier)
            for (Player* const member : members)
            {
                if (!member->IsAlive() || !sBotMgr->IsBotLoggedIn(member->GetGUID()))
                    continue;
                bool const fits = tier == 0 ? sBotLfgMgr->IsPartyTank(member) : sBotRotationMgr->IsPartyHealer(member);
                if (fits && (!pick || member->GetGUID() < pick->GetGUID()))
                {
                    pick = member;
                    role = tier == 0 ? "tank" : "healer";
                }
            }
        char const* const why = party.Leader.IsEmpty() ? "start" : !current ? "left" : "dead";
        if (!pick)
        {
            if (!party.Leader.IsEmpty() || humansChanged)
                BotEvent("Group", "controller", "leader").Guid(party.Leader).By("framework").UInt("party", groupGuid.GetCounter())
                    .Str("leader", "").Str("role", "").Str("why", why).Str("previous", party.LeaderName)
                    .UInt("humans", party.Humans.size()).Emit();
            party.Leader.Clear();
            party.LeaderName.clear();
            party.LeaderRole = "";
            continue;
        }
        std::string const previous = party.LeaderName;
        party.Leader = pick->GetGUID();
        party.LeaderName = pick->GetName();
        party.LeaderRole = role;
        BotEvent("Group", "controller", "leader").Bot(pick).By("framework").UInt("party", groupGuid.GetCounter())
            .Str("leader", party.LeaderName).Str("role", role).Str("why", why).Str("previous", previous)
            .UInt("humans", party.Humans.size()).Str("human", party.Humans.empty() ? "" : party.Humans.front()).Emit();
    }
    std::erase_if(_chatParties, [this](auto const& entry) { return !Runs.count(entry.first); });
    _chatHuman = _chatEnabled && human;
}

void BotInstanceController::UpdateChat(InstanceMap* map, uint32 now)
{
    if (!_chatCheckMs || BotOrder::After(now, _chatCheckMs))
    {
        _chatCheckMs = now + BOT_CHAT_CHECK_MS;
        RefreshLeaders(map);
    }
    if (!_chatHuman)
    {
        _chatInbox.clear();
        // An announcement waits for a human only until its moment passes.
        std::erase_if(_chatNotices, [now](auto const& entry) { return BotOrder::After(now, entry.second.ExpireMs); });
        for (auto& [group, party] : _chatParties)
            party.View.Clear();
        return;
    }

    std::vector<BotOrder::Change> changes;
    changes.swap(_chatInbox);
    for (BotOrder::Change const& change : changes)
    {
        auto const party = _chatParties.find(change.Party);
        if (party == _chatParties.end() || party->second.Humans.empty())
            continue;
        if (std::optional<BotOrderChat::Item> item = Describe(change, now))
        {
            party->second.View.Note(std::move(*item), now);
            ++party->second.Noted;
        }
        else if (change.State != BotOrder::OrderState::Issued)
            party->second.View.Forget(change.Id);
    }

    std::vector<std::pair<ObjectGuid, BotOrderChat::Item>> notices;
    notices.swap(_chatNotices);
    for (auto& [group, item] : notices)
    {
        auto const party = _chatParties.find(group);
        if (party == _chatParties.end() || party->second.Humans.empty())
            continue;
        party->second.View.Note(std::move(item), now);
        ++party->second.Noted;
    }

    for (auto& [groupGuid, party] : _chatParties)
    {
        if (party.Humans.empty() || party.Leader.IsEmpty() || !party.View.Pending())
            continue;
        Player* const leader = ObjectAccessor::GetPlayer(map, party.Leader);
        Group* const group = leader ? leader->GetGroup() : nullptr;
        if (!leader || !group || group->GetGUID() != groupGuid)
            continue;
        for (BotOrderChat::Line const& line : party.View.Flush(now, _chatConfig))
        {
            // `GuideChat`'s broadcast: the group's sessions get the packet; a bot's own copy is dropped by its socket-less
            // session, and the human reads it in the chat frame.
            WorldPackets::Chat::Chat packet;
            packet.Initialize(group->isRaidGroup() ? CHAT_MSG_RAID : CHAT_MSG_PARTY, LANG_UNIVERSAL, leader, nullptr, line.Text);
            group->BroadcastPacket(packet.Write(), false);
            ++party.Posted;

            std::string orders, kinds;
            for (uint64 const id : line.Orders)
                orders += (orders.empty() ? "" : ",") + std::to_string(id);
            for (BotOrder::OrderKind const kind : line.Kinds)
                kinds += std::string(kinds.empty() ? "" : ",") + BotOrder::KindName(kind);
            if (line.Notices)
                kinds += std::string(kinds.empty() ? "" : ",") + "notice";
            BotEvent("Group", "controller", "chat").Bot(leader).By("framework").UInt("party", groupGuid.GetCounter())
                .Str("leader", party.LeaderName).Str("label", line.Label).Str("text", line.Text).Str("orders", orders)
                .Str("kinds", kinds).UInt("notices", line.Notices).UInt("dropped", line.Dropped).UInt("bytes", line.Text.size())
                .Str("channel", group->isRaidGroup() ? "raid" : "party").UInt("humans", party.Humans.size())
                .UInt("posted", party.Posted).UInt("repeats", party.View.Repeats()).UInt("expired", party.View.Expired()).Emit();
        }
    }
}
