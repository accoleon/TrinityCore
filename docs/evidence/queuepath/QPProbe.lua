-- QPProbe: throwaway diagnostic addon for slice `queuepath` (dies with `wow_stack op=rm queuepath`).
--
-- Two client quirks this is built around, both measured in this slice:
--   * adding a slash command via SlashCmdList does NOT reach the client's own dispatch ("Type /help
--     for a listing of a few commands") - use /run <Global>() instead;
--   * a string VALUE's methods are not available (`("x"):find` is nil here), so every string
--     operation below is an explicit string.*(s, ...) call.  (`("x"):find` raising "attempt to call
--     a nil value" from inside a frame scan is how this was found.)
--
-- Output surface: the WowTestHarness overlay frame (`WthRoleOverlay`), which renders; the harness
-- overlay was switched off by the agent so its own event refresh cannot overwrite this.  Triggers
-- are CLICKS on the small buttons at UIParent's top-right, because clicks are XTEST pointer events
-- and survive both a lost X focus and a left-over open chat edit box, which eat keystrokes.
--
--   [QP]  refresh: scan every shown Button + live state
--   [R1]  static report page 1 (screen size, LFG-named frames, join/queue/dungeon globals, C_LFGInfo)

local PAGE = 40
local lines = {}
local mode = "live"

local function p(...) print("|cff33ff99[QP]|r", ...) end

local function val(v)
	local t = type(v)
	if t == "nil" then return "nil" end
	if t == "string" then
		if #v > 44 then return string.format("%q", string.sub(v, 1, 44) .. "..") end
		return string.format("%q", v)
	end
	if t == "number" then
		if v == math.floor(v) and math.abs(v) < 1e9 then return tostring(v) end
		return string.format("%.1f", v)
	end
	return tostring(v)
end

local function M(f, m)
	if type(f) ~= "table" and type(f) ~= "userdata" then return "?" end
	local fn = f[m]
	if type(fn) ~= "function" then return "-" end
	local r = { pcall(fn, f) }
	if not r[1] then return "E" end
	local o = {}
	for i = 2, math.min(#r, 3) do o[#o + 1] = val(r[i]) end
	return table.concat(o, ",")
end

local function center(f)
	local ok, l, t, w, h, sc = pcall(function()
		return f:GetLeft(), f:GetTop(), f:GetWidth(), f:GetHeight(), f:GetEffectiveScale()
	end)
	if not ok or not l or not t or not w or not h or not sc then return "?" end
	return string.format("%.0f,%.0f", (l + w / 2) * sc, (t - h / 2) * sc)
end

local function ancestors(f)
	local out = {}
	local q = f.GetParent and f:GetParent()
	while q and #out < 6 do
		out[#out + 1] = (q.GetName and q:GetName()) or "(anon)"
		q = q.GetParent and q:GetParent()
	end
	return table.concat(out, "<")
end

local function texts(f)
	local out = {}
	if type(f.GetText) == "function" then
		local ok, t = pcall(f.GetText, f)
		if ok and type(t) == "string" and t ~= "" then out[#out + 1] = t end
	end
	if type(f.GetRegions) == "function" then
		local ok, regs = pcall(f.GetRegions, f)
		if ok and type(regs) == "table" then
			for _, r in ipairs(regs) do
				if type(r.GetText) == "function" then
					local ok2, t = pcall(r.GetText, r)
					if ok2 and type(t) == "string" and t ~= "" and not string.find(t, "^Interface\\") then
						out[#out + 1] = t
					end
				end
			end
		end
	end
	if #out == 0 then return "-" end
	return string.sub(table.concat(out, "/"), 1, 46)
end

-- pre-bound probes (no per-frame closure) and an explicit-case-insensitive helper
local GETOBJ = function(o) return o:GetObjectType() end
local SHOWN = function(o) return o:IsShown() end

local function lower(s)
	local fn = string.lower or strlower
	if type(fn) ~= "function" then return s end
	local ok, r = pcall(fn, s)
	if ok and type(r) == "string" then return r end
	return s
end

local function hasword(hay, needle)
	local ok, r = pcall(string.find, hay, needle, 1, true)
	return (ok and r ~= nil) and true or false
end

local WORDS = { "role", "dungeon", "type", "list", "scroll", "find", "search", "queue", "join",
	"select", "check", "entry", "filter", "classic", "random" }

local function interesting(nm)
	local low = lower(nm)
	for i = 1, #WORDS do
		if hasword(low, WORDS[i]) then return true end
	end
	return false
end

-- surface + trigger buttons
local function surface()
	local f = _G.WthRoleOverlay
	if f and f.text and f.text.SetText then return f end
	return nil
end

local function show(pageN)
	local f = surface()
	if not f then p("no surface (is WowTestHarness loaded?)"); return end
	local from, to
	if mode == "live" then
		from, to = 1, #lines
	else
		pageN = pageN or 1
		from = (pageN - 1) * PAGE + 1
		to = math.min(#lines, pageN * PAGE)
	end
	local o = {}
	if mode ~= "live" then
		o[#o + 1] = string.format("[page %d/%d]", pageN or 1, math.max(1, math.ceil(#lines / PAGE)))
	end
	for i = from, to do o[#o + 1] = lines[i] end
	f:Show()
	f:ClearAllPoints()
	f:SetPoint("TOPLEFT", UIParent, "TOPLEFT", 640, -30)
	f:SetSize(634, 660)
	if f.text.SetFont then f.text:SetFont(GameFontNormal:GetFont(), 12, "") end
	f.text:SetText(table.concat(o, "\n"))
end

local function button(label, xoff, fn)
	local b = CreateFrame("Button", nil, UIParent)
	b:SetPoint("TOPRIGHT", UIParent, "TOPRIGHT", xoff, -2)
	b:SetSize(40, 20)
	b:SetFrameStrata("TOOLTIP")
	b:SetFrameLevel(300)
	local bg = b:CreateTexture(nil, "BACKGROUND")
	bg:SetAllPoints()
	bg:SetColorTexture(0.6, 0.1, 0.1, 0.9)
	local t = b:CreateFontString(nil, "OVERLAY", "GameFontNormalSmall")
	t:SetAllPoints()
	t:SetText(label)
	b:SetScript("OnClick", fn)
	return b
end

local function findRoot()
	for _, n in ipairs({ "PVEFrame", "LFDParentFrame", "GroupFinderFrame" }) do
		local f = _G[n]
		if f and f.IsShown and f:IsShown() then return f end
	end
	return _G.PVEFrame or _G.LFDParentFrame
end

local function scan()
	local rows, btns, findBtn, total = {}, 0, nil, 0
	local want = _G["FIND_GROUP"] or "Find Group"
	local cur = EnumerateFrames()
	while cur and total < 40000 do
		total = total + 1
		local okb, otype = pcall(GETOBJ, cur)
		local shown = false
		if okb then
			local ok3, s3 = pcall(SHOWN, cur)
			shown = (ok3 and s3) and true or false
		end
		if okb and otype == "Button" and shown then
			btns = btns + 1
			local nm = (cur.GetName and cur:GetName()) or "(unnamed)"
			local tx = texts(cur)
			if tx == want or hasword(tx, "Find Group") then findBtn = cur end
			local hasChk = type(cur.GetChecked) == "function"
			if (tx ~= "-") or interesting(nm) or hasChk then
				rows[#rows + 1] = { f = cur, nm = nm, tx = tx,
					chk = hasChk and M(cur, "GetChecked") or "",
					en = M(cur, "IsEnabled"), sh = M(cur, "IsShown"), c = center(cur) }
			end
		end
		cur = EnumerateFrames(cur)
	end
	lines = {}
	lines[#lines + 1] = string.format("%s frames=%d shownButtons=%d listed=%d",
		date("%H:%M:%S"), total, btns, #rows)
	if findBtn then
		local okc, ocl = pcall(findBtn.GetScript, findBtn, "OnClick")
		lines[#lines + 1] = string.format("FIND name=%s en=%s shown=%s c=%s onClick=%s anc=%s",
			findBtn:GetName() or "(unnamed)", M(findBtn, "IsEnabled"), M(findBtn, "IsShown"),
			center(findBtn), tostring(okc and ocl ~= nil), ancestors(findBtn))
	else
		lines[#lines + 1] = "FIND NOT FOUND"
	end
	for _, r in ipairs(rows) do
		lines[#lines + 1] = string.format("%s|en=%s sh=%s chk=%s|%s|%s", r.nm, r.en, r.sh, r.chk, r.tx, r.c)
		if #lines > 60 then break end
	end
	return findBtn, rows
end

local lastFind, lastRows = nil, nil

local function liveLines()
	local okf, mf = pcall(GetMouseFocus)
	local mfn = "nil"
	if okf and mf then
		if mf.GetName then mfn = mf:GetName() or "(unnamed)" else mfn = "(anon)" end
	end
	local okm, mode1 = pcall(GetLFGMode, 1)
	lines = {}
	lines[#lines + 1] = string.format("LIVE %s mouse=%s uiScale=%s root=%s", date("%H:%M:%S"), tostring(mfn),
		tostring(GetCVar("uiScale")), (function()
			local r = findRoot(); return r and (r:GetName() or "?") or "nil"
		end)())
	local okc, cx, cy = pcall(GetCursorPosition)
	lines[#lines + 1] = string.format("cursor=%s,%s  UIParent=%sx%s scale=%s", val(cx), val(cy),
		M(UIParent, "GetWidth"), M(UIParent, "GetHeight"), M(UIParent, "GetEffectiveScale"))
	lines[#lines + 1] = string.format("LFGRoles=%s Mode(1)=%s LFGID=%s Restrictions=%s",
		M(_G, "GetLFGRoles"), okm and val(mode1) or "E", M(_G, "GetPartyLFGID"), M(_G, "HasLFGRestrictions"))
	if lastFind then
		lines[#lines + 1] = string.format("FIND %s en=%s shown=%s c=%s anc=%s", lastFind:GetName() or "(unnamed)",
			M(lastFind, "IsEnabled"), M(lastFind, "IsShown"), center(lastFind), ancestors(lastFind))
	else
		lines[#lines + 1] = "FIND (not scanned - click QP)"
	end
	if lastRows then
		local n = 0
		for _, row in ipairs(lastRows) do
			if row.f.IsShown and row.f:IsShown() then
				n = n + 1
				lines[#lines + 1] = string.format("%s|en=%s chk=%s|%s|%s%s", row.nm, M(row.f, "IsEnabled"),
					(type(row.f.GetChecked) == "function") and M(row.f, "GetChecked") or "",
					row.tx, row.c, (row.f.IsMouseOver and row.f:IsMouseOver()) and " MOUSE" or "")
			end
			if n > 40 then break end
		end
	end
end

local function report()
	lines = {}
	lines[#lines + 1] = "STATIC " .. date("%Y-%m-%d %H:%M:%S")
	local ok, w, h = pcall(GetPhysicalScreenSize)
	lines[#lines + 1] = string.format("PhysicalScreen ok=%s %sx%s  UIParent %sx%s scale=%s eff=%s",
		tostring(ok), val(w), val(h), M(UIParent, "GetWidth"), M(UIParent, "GetHeight"),
		M(UIParent, "GetScale"), M(UIParent, "GetEffectiveScale"))
	local total, lfg = 0, {}
	local cur = EnumerateFrames()
	while cur do
		total = total + 1
		local nm = cur.GetName and cur:GetName()
		if nm then
			local low = lower(nm)
			if hasword(low, "lfg") or hasword(low, "lfd") or hasword(low, "groupfinder") or hasword(low, "pveframe") then
				lfg[#lfg + 1] = cur
			end
		end
		cur = EnumerateFrames(cur)
	end
	lines[#lines + 1] = string.format("frames total=%d lfgNamed=%d", total, #lfg)
	for i = 1, math.min(#lfg, 80) do
		local f = lfg[i]
		local ty = (f.GetObjectType and f:GetObjectType()) or "?"
		lines[#lines + 1] = string.format("  %s|%s|%s|%s", f:GetName(), ty,
			(f.IsShown and f:IsShown()) and "S" or "h", center(f))
	end
	local gs = {}
	for k, v in pairs(_G) do
		if type(k) == "string" and type(v) == "function"
			and (hasword(k, "Join") or hasword(k, "Queue") or hasword(k, "LFG") or hasword(k, "Dungeon")) then
			gs[#gs + 1] = k
		end
	end
	table.sort(gs)
	lines[#lines + 1] = "-- globals Join/Queue/LFG/Dungeon (" .. #gs .. ") --"
	for i = 1, math.min(#gs, 100) do lines[#lines + 1] = "  " .. gs[i] end
	local cl = rawget(_G, "C_LFGInfo")
	if type(cl) == "table" then
		local ks = {}
		for k, v in pairs(cl) do if type(v) == "function" then ks[#ks + 1] = "C_LFGInfo." .. tostring(k) end end
		table.sort(ks)
		lines[#lines + 1] = "-- C_LFGInfo (" .. #ks .. ") --"
		for i = 1, math.min(#ks, 60) do lines[#lines + 1] = "  " .. ks[i] end
	end
end

-- live mode: cheap lines every 2 s; the scan on the finder's open edge and at most once a minute
local ticker = CreateFrame("Frame")
ticker.t, ticker.scanT, ticker.lastShown = 0, 60, false
ticker:SetScript("OnUpdate", function(self, el)
	if mode ~= "live" then return end
	self.t = self.t + el
	if self.t < 2 then return end
	self.t = 0
	self.scanT = self.scanT + 2
	local r = findRoot()
	local shown = (r and r.IsShown and r:IsShown()) and true or false
	local edge = shown and not self.lastShown
	self.lastShown = shown
	if shown and (edge or self.scanT >= 60) then
		self.scanT = 0
		lastFind, lastRows = scan()
	end
	liveLines()
	show()
end)

function QPSLive()
	mode = "live"
	ticker.scanT = 60
	ticker.lastShown = false
	lastFind, lastRows = scan()
	liveLines()
	show()
end
function QPSReport(pageN) mode = "static"; report(); show(pageN or 1) end
function QPSScanOnly() mode = "static"; lastFind, lastRows = scan(); show(1) end

button("QP", -2, function() QPSLive() end)
button("R1", -44, function() QPSReport(1) end)
button("R2", -86, function() QPSReport(2) end)
button("R3", -128, function() QPSReport(3) end)

local ef = CreateFrame("Frame")
ef:RegisterEvent("PLAYER_LOGIN")
ef:SetScript("OnEvent", function() p("loaded. buttons: QP (live scan) R1-R3 (static report)") end)
