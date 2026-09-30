-- Item 232 A/B fixture driver (slice stacks/swapgate232 only; not shipped client content).
--
-- The heal swap needs a *living emergency* below the member the healer is casting at, for the whole
-- length of a 2.0 s cast, and it needs the same member to still be there on the next cast. The GM's
-- `.damage` is the only handle that can hold a health spread like that from the client side, and it
-- has to be sent from Lua: the chat box is busy and a human cannot land hits inside a cast window.
--
--   /sd on              start the stream (default: tank 700, low 900 every 0.6 s)
--   /sd off             stop it
--   /sd dmg <tank> <low>
--   /sd period <secs>
--
-- The spread it holds: the tank (the healer's own first choice - `ResolvePartyHealTarget` picks the
-- party's tank) a little higher than the other two members, so the "member at least N points below
-- the cast's target" clause of the policy always has a candidate.

local state = {
    tank = "Trailbot",
    low1 = "Everard",
    low2 = "Amelia",
    tankDmg = 700,
    lowDmg = 900,
    period = 0.6,
    ticker = nil,
}

local function Say(msg)
    SendChatMessage(msg, "SAY")
end

local function Hit(name, amount)
    TargetByName(name, true)
    Say(".damage " .. amount)
end

local function Cycle()
    Hit(state.tank, state.tankDmg)
    Hit(state.low1, state.lowDmg)
    Hit(state.low2, state.lowDmg)
end

local function Start()
    if state.ticker then
        state.ticker:Cancel()
    end
    state.ticker = C_Timer.NewTicker(state.period, Cycle)
    print("SwapDamage on: every " .. state.period .. "s, tank " .. state.tank .. " -" .. state.tankDmg
        .. ", " .. state.low1 .. "/" .. state.low2 .. " -" .. state.lowDmg)
end

SLASH_SWAPDAMAGE1 = "/sd"
SlashCmdList["SWAPDAMAGE"] = function(msg)
    local cmd, rest = strsplit(" ", msg or "", 2)
    cmd = string.lower(cmd or "")
    if cmd == "on" then
        Start()
    elseif cmd == "off" then
        if state.ticker then
            state.ticker:Cancel()
            state.ticker = nil
        end
        print("SwapDamage off")
    elseif cmd == "dmg" then
        local t, l = strsplit(" ", rest or "")
        state.tankDmg = tonumber(t) or state.tankDmg
        state.lowDmg = tonumber(l) or state.lowDmg
        print("SwapDamage dmg tank " .. state.tankDmg .. " low " .. state.lowDmg)
    elseif cmd == "period" then
        state.period = tonumber(rest) or state.period
        if state.ticker then
            Start()
        end
        print("SwapDamage period " .. state.period)
    else
        print("/sd on|off|dmg <tank> <low>|period <secs>")
    end
end
