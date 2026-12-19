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

#include "BotOrderChat.h"
#include <algorithm>
#include <utility>

namespace BotOrderChat
{
    namespace
    {
        std::string Render(std::string const& label, std::vector<Item const*> const& items, uint32 dropped)
        {
            // The groups, in the order their first item was noted.
            std::vector<std::pair<std::string, std::string>> keys;
            std::vector<std::vector<std::string>> whos;
            for (Item const* const item : items)
            {
                std::pair<std::string, std::string> key(item->Joiner, item->Topic);
                auto const found = std::find(keys.begin(), keys.end(), key);
                std::size_t const at = std::size_t(found - keys.begin());
                if (found == keys.end())
                {
                    keys.push_back(key);
                    whos.emplace_back();
                }
                if (!item->Who.empty() && std::find(whos[at].begin(), whos[at].end(), item->Who) == whos[at].end())
                    whos[at].push_back(item->Who);
            }
            std::string text = label + ":";
            for (std::size_t i = 0; i < keys.size(); ++i)
            {
                text += i ? "; " : " ";
                std::string part;
                for (std::size_t w = 0; w < whos[i].size(); ++w)
                    part += (w ? ", " : "") + whos[i][w];
                for (std::string const* const piece : { &keys[i].first, &keys[i].second })
                    if (!piece->empty())
                        part += (part.empty() ? "" : " ") + *piece;
                text += part;
            }
            if (dropped)
                text += " (+" + std::to_string(dropped) + " more)";
            return text;
        }
    }

    std::string Ordinal(uint32 n)
    {
        uint32 const tens = n % 100;
        char const* suffix = "th";
        if (tens < 11 || tens > 13)
            switch (n % 10)
            {
                case 1: suffix = "st"; break;
                case 2: suffix = "nd"; break;
                case 3: suffix = "rd"; break;
                default: break;
            }
        return std::to_string(n) + suffix;
    }

    std::string Compose(std::string const& label, std::vector<Item> const& items, std::size_t maxBytes, std::vector<Item>* used,
        uint32* dropped)
    {
        std::vector<Item const*> kept;
        for (Item const& item : items)
            kept.push_back(&item);
        uint32 left = 0;
        std::string text = Render(label, kept, left);
        // The lowest-priority item (the latest noted among equals) goes first until the line fits.
        while (text.size() > maxBytes && kept.size() > 1)
        {
            auto const worst = std::max_element(kept.begin(), kept.end(), [](Item const* a, Item const* b)
            {
                return a->Priority != b->Priority ? a->Priority < b->Priority : a->NotedMs < b->NotedMs;
            });
            kept.erase(worst);
            ++left;
            text = Render(label, kept, left);
        }
        if (text.size() > maxBytes)
        {
            // One item alone is too long: cut it at a character boundary.
            std::size_t cut = maxBytes > 3 ? maxBytes - 3 : 0;
            while (cut > 0 && (static_cast<unsigned char>(text[cut]) & 0xC0) == 0x80)
                --cut;
            text = text.substr(0, cut) + "...";
        }
        if (used)
            for (Item const* const item : kept)
                used->push_back(*item);
        if (dropped)
            *dropped = left;
        return text;
    }

    void View::Note(Item item, uint32 nowMs)
    {
        item.NotedMs = nowMs;
        if (item.Notice && item.Latest)
            std::erase_if(_pending, [&item](Item const& pending) { return pending.Notice && pending.Label == item.Label; });
        for (Item& pending : _pending)
        {
            if (item.Notice)
            {
                if (pending.Notice && pending.Label == item.Label && pending.Who == item.Who && pending.Joiner == item.Joiner
                    && pending.Topic == item.Topic)
                    return;
            }
            else if (item.OrderId && !pending.Notice && pending.OrderId == item.OrderId)
            {
                pending = std::move(item);
                return;
            }
        }
        _pending.push_back(std::move(item));
    }

    void View::Forget(uint64 orderId)
    {
        std::erase_if(_pending, [orderId](Item const& item) { return !item.Notice && item.OrderId == orderId; });
    }

    std::vector<Line> View::Flush(uint32 nowMs, Config const& config)
    {
        std::vector<Line> out;
        std::size_t const before = _pending.size();
        std::erase_if(_pending, [nowMs](Item const& item) { return item.ExpireMs && BotOrder::After(nowMs, item.ExpireMs); });
        _expired += uint32(before - _pending.size());
        while (!_posted.empty() && BotOrder::Diff(nowMs, _posted.front()) >= int64(config.WindowMs))
            _posted.pop_front();

        // The labels with an item pending, the one holding the most urgent item first.
        std::vector<std::pair<uint8, std::string>> labels;
        for (Item const& item : _pending)
        {
            auto const found = std::find_if(labels.begin(), labels.end(), [&](auto const& entry) { return entry.second == item.Label; });
            if (found == labels.end())
                labels.emplace_back(item.Priority, item.Label);
            else
                found->first = std::min(found->first, item.Priority);
        }
        std::stable_sort(labels.begin(), labels.end(), [](auto const& a, auto const& b) { return a.first < b.first; });

        for (auto const& [priority, label] : labels)
        {
            if (_posted.size() >= config.Lines)
                break;
            if (auto const last = _labelMs.find(label); last != _labelMs.end() && BotOrder::Diff(nowMs, last->second) < int64(config.LabelGapMs))
                continue;
            std::vector<Item> items;
            uint32 first = nowMs;
            for (Item const& item : _pending)
                if (item.Label == label)
                {
                    if (items.empty() || BotOrder::After(first, item.NotedMs))
                        first = item.NotedMs;
                    items.push_back(item);
                }
            // The moment's other items have time to join the line.
            if (BotOrder::Diff(nowMs, first) < int64(config.MergeMs))
                continue;
            std::erase_if(_pending, [&](Item const& item) { return item.Label == label; });

            std::vector<Item> used;
            Line line;
            line.Label = label;
            line.Text = Compose(label, items, config.MaxBytes, &used, &line.Dropped);
            // An announcement is noted once per occurrence by its caller: the repeat limit holds order lines only.
            bool const onlyNotices = std::all_of(used.begin(), used.end(), [](Item const& item) { return item.Notice; });
            auto const lastText = _labelText.find(label);
            if (!onlyNotices && lastText != _labelText.end() && lastText->second.first == line.Text
                && BotOrder::Diff(nowMs, lastText->second.second) < int64(config.RepeatMs))
            {
                ++_repeats;
                continue;
            }
            for (Item const& item : used)
            {
                if (item.Notice)
                {
                    ++line.Notices;
                    continue;
                }
                line.Orders.push_back(item.OrderId);
                if (std::find(line.Kinds.begin(), line.Kinds.end(), item.Kind) == line.Kinds.end())
                    line.Kinds.push_back(item.Kind);
            }
            _labelMs[label] = nowMs;
            _labelText[label] = { line.Text, nowMs };
            _posted.push_back(nowMs);
            out.push_back(std::move(line));
        }
        return out;
    }
}
