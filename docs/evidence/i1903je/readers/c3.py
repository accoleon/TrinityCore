B='src/server/game/Bots/'
def sub(f,a,b,n=1):
    s=open(f).read(); assert s.count(a)>=1,(f,a[:70],s.count(a)); open(f,'w').write(s.replace(a,b,n))
p=B+'BotAIStandSpot.cpp'
sub(p,'''        Unit* U;
        float Range;
        char const* Name;
    };''','''        Unit* U;
        float Range;
        char const* Name;
        float LeaveYd = 0.0f;       // the stand held is kept this far (0: `Range`)
    };''')
sub(p,'''            needs.push_back({ anchor, std::min(healRange, stackYd), anchorRole });''','''            needs.push_back({ anchor, std::min(healRange, stackYd), anchorRole,
                BotHealerReach::StackLeaveYd(std::min(healRange, stackYd), healRange, anchor == tank && BotPullApproachOrders::AtGatherStand(me)
                    && !BotPullApproachOrders::JailerFights(me)) });''')
sub(p,'''            char const* miss = need.U->GetExactDist(x, y, z) > need.Range - margin ?''','''            float const range = margin <= 0.0f && need.LeaveYd > 0.0f ? need.LeaveYd : need.Range - margin;
            char const* miss = need.U->GetExactDist(x, y, z) > range ?''')
sub(B+'BotHealerReach.h','''    struct Member
    {''','''    /// At a gather's stand the healer walks up to within \\a stackYd of the tank and keeps that stand until the tank is this much
    /// farther: the tank steps round its pack all the time, and each walk after it costs a heal.
    constexpr float STACK_SLACK_YD = 8.0f;

    /// How far the tank may stand from a stand the healer holds, of its heal reach \\a healRange.
    inline float StackLeaveYd(float stackYd, float healRange, bool gatherStand)
    {
        return gatherStand ? std::min(healRange, stackYd + STACK_SLACK_YD) : stackYd;
    }

    struct Member
    {''')
open('tests/game/BotHealerReach.cpp','a').write('''
TEST_CASE("Healer reach: a gather's stand is kept while the tank steps round its pack", "[bothealerreach]")
{
    CHECK(StackLeaveYd(12.0f, 40.0f, true) == 20.0f);
    CHECK(StackLeaveYd(12.0f, 15.0f, true) == 15.0f);
    CHECK(StackLeaveYd(6.0f, 40.0f, false) == 6.0f);
    CHECK(StackLeaveYd(40.0f, 40.0f, false) == 40.0f);
}
''')
