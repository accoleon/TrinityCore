-- WTH secure probe block (item 560). Appended to a replaced Blizzard file; all fields plain data.
WTH_ADDON_CONTROL = { loaded = true, secureAtLoad = issecure(), runs = {}, actionEvents = {} }
do
	local P = WTH_ADDON_CONTROL
	local function S(v) local ok, s = pcall(tostring, v); return ok and s or "<unprintable>" end
	local candidates = {
		{ "UnitHealth(player)", function() return UnitHealth("player") end },
		{ "UnitHealthMax(player)", function() return UnitHealthMax("player") end },
		{ "UnitPower(player)", function() return UnitPower("player") end },
		{ "UnitHealth(target)", function() return UnitHealth("target") end },
		{ "UnitHealthMax(target)", function() return UnitHealthMax("target") end },
		{ "UnitPower(target)", function() return UnitPower("target") end },
		{ "UnitCastingInfo(target)", function() return select(5, UnitCastingInfo("target")) end },
		{ "UnitGetTotalAbsorbs(player)", function() return UnitGetTotalAbsorbs("player") end },
		{ "GetUnitSpeed(player)", function() return GetUnitSpeed("player") end },
	}
	local function run(tag)
		local r = { tag = tag, issecure = issecure(), combat = InCombatLockdown() and true or false }
		local ok, err = pcall(TargetUnit, "player")
		r.protectedCallOk = ok; r.protectedCallErr = ok and "" or S(err)
		local ok2, same = pcall(function() return UnitIsUnit("target", "player") end)
		r.targetIsPlayer = ok2 and S(same) or S(same)
		pcall(ClearTarget)
		r.secret = {}
		for _, c in ipairs(candidates) do
			local okc, v = pcall(c[2])
			local e = { call = c[1], ok = okc }
			if okc then
				e.type = type(v)
				e.isSecret = issecretvalue and issecretvalue(v) and true or false
				if e.isSecret then
					local o1, e1 = pcall(function() return v + 0 end)
					e.addOk = o1; e.addErr = o1 and "" or S(e1)
					local o2, e2 = pcall(function() return v > 0 end)
					e.cmpOk = o2; e.cmpErr = o2 and "" or S(e2)
					local o3, e3 = pcall(function() return v == 1 end)
					e.eqOk = o3; e.eqErr = o3 and "" or S(e3)
				end
			else e.err = S(v) end
			r.secret[#r.secret + 1] = e
		end
		return r
	end
	WTH_ADDON_RUN = run
	local f = CreateFrame("Frame")
	f:RegisterEvent("PLAYER_ENTERING_WORLD")
	f:RegisterEvent("PLAYER_REGEN_DISABLED")
	f:RegisterEvent("ADDON_ACTION_BLOCKED")
	f:RegisterEvent("ADDON_ACTION_FORBIDDEN")
	f:SetScript("OnEvent", function(_, event, a, b)
		if event == "ADDON_ACTION_BLOCKED" or event == "ADDON_ACTION_FORBIDDEN" then
			P.actionEvents[#P.actionEvents + 1] = { event = event, addon = S(a), func = S(b) }
		else
			P.runs[#P.runs + 1] = run(event)
			if event == "PLAYER_ENTERING_WORLD" then
				C_Timer.After(6, function() P.runs[#P.runs + 1] = run("timer6s") end)
			end
		end
	end)
end
local pf = CreateFrame("Frame")
pf:RegisterEvent("PLAYER_ENTERING_WORLD")
pf:RegisterEvent("PLAYER_REGEN_DISABLED")
pf:SetScript("OnEvent", function()
	C_Timer.After(10, function() if WTH.MarkDirty then WTH.MarkDirty(true) end end)
end)
