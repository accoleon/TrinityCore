import re
T='/home/accoleon/wowmidnight/stacks/active/i1903nk/tree/'; W='/home/accoleon/wowmidnight-runtime/evidence/i1903nk/ut/'
h=open(T+'src/server/game/Bots/BotResourcePlanner.h').read(); c=open(T+'src/server/game/Bots/BotResourcePlanner.cpp').read(); t=open(T+'tests/game/BotResourceOrders.cpp').read()
def struct(n):
    ns=h[h.index('namespace BotDefensivePlan'):]; i=ns.index('    struct '+n+'\n'); return ns[i:ns.index('\n    };\n',i)+8]
o='#include <vector>\n#include <algorithm>\n#include <cstdint>\n#include <cstdio>\n#include <cstdlib>\n#include <optional>\nusing uint32=uint32_t;using int64=int64_t;using int32=int32_t;using uint8=uint8_t;using uint64=uint64_t;\nnamespace BotDefensivePlan{ inline int64 Diff(uint32 a,uint32 b){return int32(a-b);} inline bool After(uint32 a,uint32 b){return Diff(a,b)>0;}\n'
o+=struct('Defensive')+struct('BurstWindow')+struct('FightUse')
i=h.index('    std::vector<FightUse> PlanFight('); o+=h[i:h.index(';',i)+1]+'\n'
i=c.index('    namespace\n    {\n        constexpr uint32 UsualLeadMs'); o+=c[i:c.index('    void KeepLandingHits(',i)]
i=c.index('    bool KeptForFight('); o+=c[i:c.index('    bool AnsweredByShort(',i)]+'}\n'
o+='int bad=0,all=0;\n#define CHECK(...) do{++all;if(!(__VA_ARGS__)){++bad;printf("FAIL %d %s\\n",__LINE__,#__VA_ARGS__);}}while(0)\n#define CHECK_FALSE(...) CHECK(!(__VA_ARGS__))\n#define REQUIRE CHECK\n'
o+=re.search(r'.*constexpr uint32 Now = .*',t)[0]+'\n'
for l in re.findall(r'^ *constexpr uint32 (?:Long|Middle|Short)\b.*$|^ *constexpr uint32 .*\bLong\b.*$',t,re.M)[:3]: o+=l.strip()+'\n'
n=0
for m in re.finditer(r'TEST_CASE\((.*?)\)\n\{\n(.*?)\n\}\n',t,re.S):
    if 'PlanFight(' in m[2]: o+=f'void t{n}()\n{{\n{m[2]}\n}}\n'; print(m[1]); n+=1
o+='int main(){'+''.join(f't{i}();' for i in range(n))+'printf("checks %d failed %d\\n",all,bad);return bad;}\n'
open(W+'a.cpp','w').write(o)
