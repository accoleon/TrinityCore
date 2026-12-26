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
#include "QueryDataCache.h"
#include <atomic>
#include <string>
#include <thread>
#include <vector>

TEST_CASE("QueryDataCache: an answer is built once for each locale", "[QueryDataCache]")
{
    QueryDataCache<std::string> cache;
    int built = 0;
    auto build = [&](char const* text) { return [&built, text] { ++built; return std::string(text); }; };

    std::string const& english = cache.GetOrBuild(LOCALE_enUS, build("Wolf"));
    std::string const& german = cache.GetOrBuild(LOCALE_deDE, build("Wolf (de)"));
    REQUIRE(english == "Wolf");
    REQUIRE(german == "Wolf (de)");
    REQUIRE(built == 2);

    REQUIRE(&cache.GetOrBuild(LOCALE_enUS, build("other")) == &english);
    REQUIRE(&cache.GetOrBuild(LOCALE_deDE, build("other")) == &german);
    REQUIRE(built == 2);
}

TEST_CASE("QueryDataCache: a reset drops the answers", "[QueryDataCache]")
{
    QueryDataCache<std::string> cache;
    cache.GetOrBuild(LOCALE_enUS, [] { return std::string("old"); });
    cache.Reset();
    REQUIRE(cache.GetOrBuild(LOCALE_enUS, [] { return std::string("new"); }) == "new");
}

TEST_CASE("QueryDataCache: a move takes the answers along", "[QueryDataCache]")
{
    QueryDataCache<std::string> from;
    std::string const* data = &from.GetOrBuild(LOCALE_enUS, [] { return std::string("moved"); });
    QueryDataCache<std::string> to(std::move(from));
    REQUIRE(&to.GetOrBuild(LOCALE_enUS, [] { return std::string("rebuilt"); }) == data);
    REQUIRE(from.GetOrBuild(LOCALE_enUS, [] { return std::string("rebuilt"); }) == "rebuilt");

    from = std::move(to);
    REQUIRE(&from.GetOrBuild(LOCALE_enUS, [] { return std::string("rebuilt"); }) == data);
}

TEST_CASE("QueryDataCache: threads that ask at once get the same answers", "[QueryDataCache]")
{
    for (int round = 0; round < 200; ++round)
    {
        QueryDataCache<std::string> cache;
        std::atomic<int> ready = 0;
        std::vector<std::vector<std::string const*>> seen(4);
        std::vector<std::thread> threads;
        for (std::size_t t = 0; t < seen.size(); ++t)
            threads.emplace_back([&, t]
            {
                ++ready;
                while (ready < int(seen.size())) { }
                for (uint8 i = 0; i < TOTAL_LOCALES; ++i)
                {
                    uint8 const locale = uint8((i + t * 3) % TOTAL_LOCALES);
                    seen[t].push_back(nullptr);
                    seen[t].back() = &cache.GetOrBuild(LocaleConstant(locale), [&] { return std::to_string(locale); });
                }
            });
        for (std::thread& thread : threads)
            thread.join();

        for (std::size_t t = 0; t < seen.size(); ++t)
            for (uint8 i = 0; i < TOTAL_LOCALES; ++i)
            {
                uint8 const locale = uint8((i + t * 3) % TOTAL_LOCALES);
                std::string const& data = cache.GetOrBuild(LocaleConstant(locale), [] { return std::string("missing"); });
                if (seen[t][i] != &data || data != std::to_string(locale))
                    FAIL("thread " << t << " got another answer for locale " << int(locale));
            }
    }
}
