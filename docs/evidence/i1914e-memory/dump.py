# adds the slice-only lookup dump to the working copy; argument: base | cand
import sys
mode=sys.argv[1]
q='''p=&x.QueryData[l];''' if mode=='base' else ''
p='src/server/game/DataStores/DB2Stores.cpp'
s=open(p).read()
s+='''
#include <cstdio>
#include "ByteBuffer.h"
void DumpStores(FILE* out)
{
    for (auto const& [hash, store] : _stores)
    {
        uint64 h = 1469598103934665603ull; uint32 rows = 0;
        for (uint32 id = 0; id < store->GetNumRows(); ++id)
        {
            if (!store->HasRecord(id)) continue;
            ++rows; ByteBuffer b; store->WriteRecord(id, LOCALE_enUS, b);
            for (std::size_t i = 0; i < b.size(); ++i) h = (h ^ b[i]) * 1099511628211ull;
        }
        fprintf(out, "store\\t%s\\trows %u\\thash %016llx\\n", store->GetFileName().c_str(), rows, (unsigned long long)h);
        fprintf(out, "#size\\t%s\\trecords %.1f MB\\tindex %.1f MB\\n", store->GetFileName().c_str(), rows * double(store->GetLoadInfo()->Meta->GetRecordSize()) / 1048576, store->GetNumRows() * 8.0 / 1048576);
    }
}
'''
s=s.replace('#include "DB2Stores.h"\n','#include "DB2Stores.h"\n#include "DB2Meta.h"\n',1)
open(p,'w').write(s)
def pk(kind):
    if mode=='base': return 'x.QueryData[l]'
    return 'x.GetCachedQueryData(LocaleConstant(l))'
p='src/server/game/World/World.cpp'
s=open(p).read()
f='''
#include <cstdio>
#include <algorithm>
#include "BotSpawnIndex.h"
#include "BotQuestMgrInternal.h"
#include "ItemTemplate.h"
#include "SpellInfo.h"
#include "WorldPacket.h"
void DumpStores(FILE* out);
static uint64 Fnv(uint64 h, void const* d, std::size_t n) { for (std::size_t i = 0; i < n; ++i) h = (h ^ static_cast<uint8 const*>(d)[i]) * 1099511628211ull; return h; }
static uint64 FnvS(uint64 h, std::string_view v) { return Fnv(Fnv(h, v.data(), v.size()), "|", 1); }
static uint64 const F0 = 1469598103934665603ull;
template<class M, class F> static void DumpMap(FILE* out, char const* name, M const& m, F f)
{
    std::vector<uint32> ids; for (auto const& [id, _] : m) ids.push_back(id); std::ranges::sort(ids);
    fprintf(out, "%s\\tcount %zu\\n", name, ids.size());
    for (uint32 l = 0; l < TOTAL_LOCALES; ++l)
    {
        if (l == LOCALE_none) continue;
        uint64 all = F0; std::size_t n = 0, bytes = 0;
        for (uint32 id : ids)
        {
            auto const& x = f(m.at(id)); auto const& d = PACKET; uint64 h = d.empty() ? F0 : Fnv(F0, d.data(), d.size()); bytes += d.size();
            all = Fnv(all, &h, 8);
            if (n++ % 4000 == 0) fprintf(out, "%s\\tlocale %u\\tid %u\\tsize %zu\\thash %016llx\\n", name, l, id, d.size(), (unsigned long long)h);
        }
        fprintf(out, "%s\\tlocale %u\\tbytes %zu\\thash %016llx\\n", name, l, bytes, (unsigned long long)all);
    }
}
static void DumpLookups()
{
    FILE* out = fopen("/logs/lookups.txt", "w");
    DumpStores(out);
    DumpMap(out, "creature", sObjectMgr->GetCreatureTemplates(), [](auto const& v) -> auto const& { return v; });
    DumpMap(out, "gameobject", sObjectMgr->GetGameObjectTemplates(), [](auto const& v) -> auto const& { return v; });
    DumpMap(out, "quest", sObjectMgr->GetQuestTemplates(), [](auto const& v) -> auto const& { return *v; });
    uint64 h = F0; uint32 n = 0;
    for (uint32 id = 0; id < 600000; ++id)
        for (uint32 l = 0; l < TOTAL_LOCALES; ++l)
            if (int32 const* d = sDB2Manager.GetBroadcastTextDuration(id, LocaleConstant(l))) { ++n; h = Fnv(Fnv(Fnv(h, &id, 4), &l, 4), d, 4); }
    fprintf(out, "text durations\\tcount %u\\thash %016llx\\n", n, (unsigned long long)h);
    h = F0; n = 0;
    for (uint32 id = 0; id < 400000; ++id)
        for (uint32 l = 0; l < TOTAL_LOCALES; ++l)
        {
            LocaleConstant loc = LocaleConstant(l);
            if (auto const* t = sObjectMgr->GetQuestOfferRewardLocale(id)) { ++n; h = FnvS(h, ObjectMgr::GetLocaleString(t->RewardText, loc)); }
            if (auto const* t = sObjectMgr->GetQuestRequestItemsLocale(id)) { ++n; h = FnvS(h, ObjectMgr::GetLocaleString(t->CompletionText, loc)); }
            if (auto const* t = sObjectMgr->GetPageTextLocale(id)) { ++n; h = FnvS(h, ObjectMgr::GetLocaleString(t->Text, loc)); }
            if (auto const* t = sObjectMgr->GetPointOfInterestLocale(id)) { ++n; h = FnvS(h, ObjectMgr::GetLocaleString(t->Name, loc)); }
            if (id < 20000 && sObjectMgr->GetTrinityString(id)) { ++n; h = FnvS(h, sObjectMgr->GetTrinityString(id, loc)); }
            for (uint32 o = 0; o < 8; ++o)
                if (auto const* t = sObjectMgr->GetGossipMenuItemsLocale(id, o)) { ++n; h = FnvS(FnvS(h, ObjectMgr::GetLocaleString(t->OptionText, loc)), ObjectMgr::GetLocaleString(t->BoxText, loc)); }
        }
    fprintf(out, "other locale texts\\tcount %u\\thash %016llx\\n", n, (unsigned long long)h);
    std::vector<uint64> hs;
    sSpellMgr->ForEachSpellInfo([&](SpellInfo const* s)
    {
        uint64 x = Fnv(F0, &s->Id, 4); x = Fnv(x, &s->Difficulty, sizeof(s->Difficulty)); x = Fnv(x, &s->Attributes, 4); x = Fnv(x, &s->AttributesEx, 4); x = FnvS(x, (*s->SpellName)[LOCALE_enUS]);
        for (SpellEffectInfo const& e : s->GetEffects()) { x = Fnv(x, &e.Effect, 4); x = Fnv(x, &e.BasePoints, sizeof(e.BasePoints)); x = Fnv(x, &e.MiscValue, 4); }
        hs.push_back(x);
        if (s->Id % 20000 == 1) fprintf(out, "spell\\tid %u\\tdifficulty %u\\thash %016llx\\n", s->Id, uint32(s->Difficulty), (unsigned long long)x);
    });
    std::ranges::sort(hs); fprintf(out, "spell\\tcount %zu\\thash %016llx\\n", hs.size(), (unsigned long long)Fnv(F0, hs.data(), hs.size() * 8));
    std::vector<uint32> items; for (auto const& [id, _] : sObjectMgr->GetItemTemplateStore()) items.push_back(id);
    std::ranges::sort(items); h = F0; n = 0;
    for (uint32 id : items)
    {
        ItemTemplate const* t = sObjectMgr->GetItemTemplate(id); uint32 v[4] = { id, t->GetQuality(), t->GetClass(), uint32(t->GetBaseItemLevel()) };
        uint64 x = FnvS(Fnv(F0, v, 16), t->GetName(LOCALE_enUS)); h = Fnv(h, &x, 8);
        if (n++ % 4000 == 0) fprintf(out, "item\\tid %u\\thash %016llx\\n", id, (unsigned long long)x);
    }
    fprintf(out, "item\\tcount %u\\thash %016llx\\n", n, (unsigned long long)h);
    h = F0; n = 0;
    for (uint32 e = 0; e < 700000; ++e)
        for (auto const* t : { &BotSpawnIndex::Creatures(), &BotSpawnIndex::GameObjects() })
            for (auto const& s : t->Of(e)) { ++n; h = Fnv(Fnv(Fnv(h, &s.SpawnId, 8), &s.Order, 4), &s.X, 12); }
    fprintf(out, "bot spawn index\\tcount %u\\thash %016llx\\n", n, (unsigned long long)h);
    h = F0; n = 0;
    for (std::size_t i = 0; i < items.size(); i += 5)
        for (uint32 c : BotQuestDetail::GetItemSourceCreatures(items[i])) { ++n; h = Fnv(h, &c, 4); }
    fprintf(out, "bot item source creatures\\tcount %u\\thash %016llx\\n", n, (unsigned long long)h);
    fclose(out);
}
'''.replace('PACKET',pk(''))
k=s.index('World::World()'); k=s.rfind('\n\n',0,k)+2
s=s[:k]+f+s[k:]
a='    return true;\n}\n\nvoid World::SetForcedWarModeFactionBalanceState'
assert s.count(a)==1
s=s.replace(a,'    DumpLookups();\n'+a)
open(p,'w').write(s)
