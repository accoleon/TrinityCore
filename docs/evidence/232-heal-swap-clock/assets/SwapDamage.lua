-- Item 232 A/B fixture driver (slice stacks/healswap232 only; not shipped client content).
--
-- The heal swap needs a *living emergency* below the member the healer is casting at, for the whole
-- length of a 2.0 s cast, and it needs the same member to still be there on the next cast. The GM's
-- `.damage` is the only handle that can hold a health spread like that from the client side, and it
-- has to be sent from Lua: the chat box is busy and a human cannot land hits inside a cast window.
--
-- **Fixed in this slice** (`stacks/healswap232`): the parked run's copy selected the member with
-- `TargetByName(name, true)`, which this client build no longer has - measured, twice:
--
--   /run print("TBN",tostring(TargetByName),...)
--   TBN nil RMT nil TU function: 0000000001374EE8
--
-- so every `Hit` raised and *no* `.damage` line ever reached the server (the parked run's
-- `GM.log` has no `Command: damage` at all, only the two commands it typed by hand). The
-- replacements are gone too: `RunMacroText` is nil, and `TargetUnit` is Blizzard-only - calling it
-- from addon code raises the taint popup "ForceTaint_Strong has been blocked from an action only
-- available to the Blizzard UI". An addon therefore *cannot* select the member it damages.
--
-- The stream rides the GM's own selection instead: select once from outside (`/target Trailbot`),
-- then this addon sends `.damage <dmg>` on that one member at the fixture's cadence, while the
-- instance's own combat holds the others where it holds them. `state.target` is the label the
-- operator reports, not an address the addon can use.
--
--   /sd on                 start the stream (default: 3000 every 0.6 s, on the selected member)
--   /sd off                stop it
--   /sd dmg <amount>       how hard each hit is (one member: this is the whole stream)
--   /sd period <secs>
--   /sd target <name>      the label reported back (the GM must have it selected)

local state = {
    target = "Trailbot",
    dmg = 3000,
    period = 0.6,
    ticker = nil,
}

local function Say(msg)
    SendChatMessage(msg, "SAY")
end

-- The member is the GM's current selection: `.damage` reads `handler->getSelectedUnit()`, and this
-- client gives an addon no way to change that (see the header).
local function Hit(amount)
    Say(".damage " .. amount)
end

local function Cycle()
    Hit(state.dmg)
end

local function Start()
    if state.ticker then
        state.ticker:Cancel()
    end
    state.ticker = C_Timer.NewTicker(state.period, Cycle)
    print("SwapDamage on: every " .. state.period .. "s, -" .. state.dmg .. " on the selected member ("
        .. state.target .. ")")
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
        local amount = tonumber((strsplit(" ", rest or ""))) or state.dmg
        state.dmg = amount
        print("SwapDamage dmg " .. state.dmg .. " on the selected member (" .. state.target .. ")")
    elseif cmd == "period" then
        state.period = tonumber(rest) or state.period
        if state.ticker then
            Start()
        end
        print("SwapDamage period " .. state.period)
    elseif cmd == "target" then
        state.target = (rest ~= "" and rest) or state.target
        print("SwapDamage label " .. state.target .. " (the GM must have it selected)")
    else
        print("/sd on|off|dmg <amount>|period <secs>|target <name>")
    end
end
