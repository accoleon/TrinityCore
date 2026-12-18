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

#include "tc_catch2.h"
#include "BotOrderChat.h"

using namespace BotOrderChat;

namespace
{
    constexpr uint32 Now = 100000;

    BotOrderChat::Item Kick(uint64 id, std::string who, std::string topic, uint8 priority = 3, uint32 expire = 0)
    {
        BotOrderChat::Item item;
        item.Label = "Kick";
        item.Who = std::move(who);
        item.Joiner = "on";
        item.Topic = std::move(topic);
        item.OrderId = id;
        item.Kind = BotOrder::OrderKind::Kick;
        item.Priority = priority;
        item.ExpireMs = expire;
        return item;
    }

    BotOrderChat::Item Soak(uint64 id, std::string who)
    {
        BotOrderChat::Item item;
        item.Label = "Soak";
        item.Who = std::move(who);
        item.Joiner = "in";
        item.Topic = "Hungering Pyre";
        item.OrderId = id;
        item.Kind = BotOrder::OrderKind::Soak;
        item.Priority = 2;
        return item;
    }
}

TEST_CASE("Chat view: a line names the player and the ability, grouped by what it is about", "[botchat]")
{
    std::vector<BotOrderChat::Item> const items = { Kick(1, "Brorzel", "Icebound Flames (Scrollsage Iku)"),
        Kick(2, "Vorgufen (2nd)", "Icebound Flames (Scrollsage Iku)"), Kick(3, "Kriadrar", "Frost Bolt (Iku)") };
    std::vector<BotOrderChat::Item> used;
    uint32 dropped = 9;
    REQUIRE(Compose("Kick", items, 255, &used, &dropped)
        == "Kick: Brorzel, Vorgufen (2nd) on Icebound Flames (Scrollsage Iku); Kriadrar on Frost Bolt (Iku)");
    REQUIRE(used.size() == 3);
    REQUIRE(dropped == 0);
    REQUIRE(Ordinal(1) == "1st");
    REQUIRE(Ordinal(2) == "2nd");
    REQUIRE(Ordinal(3) == "3rd");
    REQUIRE(Ordinal(11) == "11th");
    REQUIRE(Ordinal(22) == "22nd");
}

TEST_CASE("Chat view: a line over the limit leaves the lowest-priority items out and counts them", "[botchat]")
{
    std::vector<BotOrderChat::Item> items;
    for (uint64 n = 0; n < 30; ++n)
        items.push_back(Kick(n + 1, "Member" + std::to_string(n), "Cast" + std::to_string(n), n == 29 ? 1 : 5));
    std::vector<BotOrderChat::Item> used;
    uint32 dropped = 0;
    std::string const text = Compose("Kick", items, 255, &used, &dropped);
    REQUIRE(text.size() <= 255);
    REQUIRE(dropped > 0);
    REQUIRE(used.size() + dropped == items.size());
    REQUIRE(text.find("Member29 on Cast29") != std::string::npos);   // the most urgent stays
    REQUIRE(text.find(" more)") != std::string::npos);
}

TEST_CASE("Chat view: items of one moment merge, a label waits its gap, a repeated line is held", "[botchat]")
{
    Config config;
    View view;
    view.Note(Kick(1, "Brorzel", "Icebound Flames"), Now);
    REQUIRE(view.Flush(Now + 100, config).empty());     // the moment's other items may still join
    view.Note(Kick(2, "Vorgufen", "Icebound Flames"), Now + 150);
    std::vector<Line> lines = view.Flush(Now + config.MergeMs, config);
    REQUIRE(lines.size() == 1);
    REQUIRE(lines[0].Text == "Kick: Brorzel, Vorgufen on Icebound Flames");
    REQUIRE(lines[0].Orders == std::vector<uint64>{ 1, 2 });

    // Within the label's gap the next kick waits, then posts alone.
    view.Note(Kick(3, "Kriadrar", "Frost Bolt"), Now + 500);
    REQUIRE(view.Flush(Now + 900, config).empty());
    lines = view.Flush(Now + config.MergeMs + config.LabelGapMs, config);
    REQUIRE(lines.size() == 1);
    REQUIRE(lines[0].Text == "Kick: Kriadrar on Frost Bolt");

    // The same line again within RepeatMs is not posted.
    view.Note(Kick(4, "Kriadrar", "Frost Bolt"), Now + 5000);
    REQUIRE(view.Flush(Now + 5400, config).empty());
    REQUIRE(view.Repeats() == 1);
    // After it, it is.
    view.Note(Kick(5, "Kriadrar", "Frost Bolt"), Now + 20000);
    REQUIRE(view.Flush(Now + 20400, config).size() == 1);
}

TEST_CASE("Chat view: at most Lines lines a window, the most urgent label first", "[botchat]")
{
    Config config;
    config.Lines = 2;
    View view;
    char const* labels[] = { "Stand", "Kick", "Soak" };
    uint8 priorities[] = { 8, 1, 2 };
    for (uint64 n = 0; n < 3; ++n)
    {
        BotOrderChat::Item item = Kick(n + 1, "M" + std::to_string(n), "X");
        item.Label = labels[n];
        item.Priority = priorities[n];
        view.Note(item, Now);
    }
    std::vector<Line> lines = view.Flush(Now + config.MergeMs, config);
    REQUIRE(lines.size() == 2);
    REQUIRE(lines[0].Label == "Kick");
    REQUIRE(lines[1].Label == "Soak");
    // The stand line waits for the window.
    REQUIRE(view.Flush(Now + config.MergeMs + 100, config).empty());
    lines = view.Flush(Now + config.MergeMs + config.WindowMs, config);
    REQUIRE(lines.size() == 1);
    REQUIRE(lines[0].Label == "Stand");
}

TEST_CASE("Chat view: an item whose order closed or whose moment passed is not posted", "[botchat]")
{
    Config config;
    View view;
    view.Note(Kick(1, "Brorzel", "Icebound Flames", 3, Now + 200), Now);
    view.Note(Soak(2, "Raereil"), Now);
    view.Note(Soak(3, "Kriadrar"), Now);
    view.Forget(3);
    std::vector<Line> const lines = view.Flush(Now + config.MergeMs, config);
    REQUIRE(lines.size() == 1);
    REQUIRE(lines[0].Text == "Soak: Raereil in Hungering Pyre");
    REQUIRE(view.Expired() == 1);
    REQUIRE(!view.Pending());
}
