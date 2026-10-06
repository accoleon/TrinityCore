-------------------------------------------------------------------------------
-- WBMail.lua - temporary probe module for the item-346 warbound-mail session.
--
-- Lives only in the slice's own copy of the harness (stacks/active/<slice>/client).
-- Purpose: read the mail frames' REAL geometry and enable state back out of the
-- client instead of measuring them off a screenshot, and to try the protected
-- calls from a place that can report the exact error string.
--
-- Output: WTH.Print -> chat frame (visible in a shot) AND saved into
-- WowTestHarnessDB.mailprobe on PLAYER_LOGOUT (i.e. on /reload), so the file
-- WTF/Account/<acct>/SavedVariables/WowTestHarness.lua carries it.
--
-- Commands: /wth mail <sub>
--   clear                      forget the accumulator
--   cursor                     cursor UI pos, mouse-focus frame, UIParent scale/size
--   globals <needle>           _G names containing <needle> (chunks of 12)
--   rect <Name>[ ...]          geometry of each named widget
--   state                      send-frame state (texts, button enabled, attachment)
--   setto <recipient>          SetText + fire OnTextChanged + the client's update fns
--   attach <bag> <slot>        PickupContainerItem + ClickSendMailItemButton(1)
--   sendmail                   call the client's own SendMailFrame_SendMail()
--   clickmail                  run SendMailMailButton's own OnClick script
--   send [name] [subj] [body]  pcall SendMail(...) and report the exact error
--   showmail                   try to (re)open the mail frame from the addon
--   macro [recipient] [bag] [slot]   CreateMacro/EditMacro + SetBinding + RunMacro
--   sv                         report the accumulator size
-------------------------------------------------------------------------------

local ADDON_NAME, WTH = ...

local out = {}

local function S(v)
	if v == nil then return "nil" end
	local t = type(v)
	if t == "string" then return v end
	if t == "number" then
		if v == math.floor(v) and math.abs(v) < 1e15 then return string.format("%d", v) end
		return string.format("%.4f", v)
	end
	if t == "boolean" then return tostring(v) end
	return "<" .. t .. ">"
end

local function say(...)
	local parts = {}
	local n = select("#", ...)
	for i = 1, n do parts[#parts + 1] = S((select(i, ...))) end
	local line = table.concat(parts, " ")
	out[#out + 1] = line
	if #out > 600 then table.remove(out, 1) end
	WTH.Print("[mail] " .. line)
end
WTH.WBMailSay = say

-- safe call helpers -----------------------------------------------------------
-- val(fn, ...) -> first return of a pcall, or "ERR:<msg>"
local function val(fn, ...)
	if type(fn) ~= "function" then return "absent" end
	local r = { pcall(fn, ...) }
	if not r[1] then return "ERR:" .. tostring(r[2]) end
	if r[2] == nil then return "nil" end
	return r[2]
end

local function gcall(name, ...)
	local fn = (WTH.ResolveGlobal and WTH.ResolveGlobal(name)) or _G[name]
	if type(fn) ~= "function" then return false, "absent" end
	local r = { pcall(fn, ...) }
	if not r[1] then return false, tostring(r[2]) end
	return true, r[2]
end

local function isWidget(o)
	return type(o) == "table" and type(o.GetObjectType) == "function"
end

local function nameOf(o)
	if o == nil then return "nil" end
	if type(o) ~= "table" then return "<" .. type(o) .. ">" end
	local ok, n = pcall(function() return o:GetName() end)
	if ok and n then return n end
	return "<anon>"
end

local function rectOf(f)
	if not isWidget(f) then return nameOf(f) .. " NOT-A-WIDGET" end
	local parts = { nameOf(f) }
	local function add(k, fn)
		if type(fn) ~= "function" then parts[#parts + 1] = k .. "=n/a" return end
		local ok, v = pcall(fn, f)
		parts[#parts + 1] = k .. "=" .. (ok and S(v) or "ERR")
	end
	local function add2(k, fn)
		if type(fn) ~= "function" then parts[#parts + 1] = k .. "=n/a" return end
		local ok, a, b = pcall(fn, f)
		parts[#parts + 1] = k .. "=" .. (ok and (S(a) .. "," .. S(b)) or "ERR")
	end
	local function add4(k, fn)
		if type(fn) ~= "function" then parts[#parts + 1] = k .. "=n/a" return end
		local ok, a, b, c, d = pcall(fn, f)
		parts[#parts + 1] = k .. "=" .. (ok and (S(a) .. "," .. S(b) .. "," .. S(c) .. "," .. S(d)) or "ERR")
	end
	add("L", f.GetLeft); add("B", f.GetBottom); add("W", f.GetWidth); add("H", f.GetHeight)
	add2("C", f.GetCenter)
	add4("BR", f.GetBoundsRect)
	add4("R", f.GetRect)
	parts[#parts + 1] = "es=" .. S(val(f.GetEffectiveScale, f)) .. " s=" .. S(val(f.GetScale, f))
	local p = f.GetParent and f:GetParent() or nil
	parts[#parts + 1] = "parent=" .. nameOf(p)
	if type(f.GetPoint) == "function" then
		local ok, pt, rel, relp, x, y = pcall(f.GetPoint, f, 1)
		parts[#parts + 1] = "P1=" .. (ok and (S(pt) .. "/" .. nameOf(rel) .. "/" .. S(relp) .. "/" .. S(x) .. "," .. S(y)) or "ERR")
	end
	add("shown", f.IsShown); add("visible", f.IsVisible)
	add("enabled", f.IsEnabled)
	local txt = val(f.GetText, f)
	if type(txt) == "string" and txt ~= "" then parts[#parts + 1] = "text=" .. txt end
	return table.concat(parts, " ")
end

local function globalsList(needle, limit)
	local lo = string.lower(needle)
	local names = {}
	for k in pairs(_G) do
		if type(k) == "string" and string.find(string.lower(k), lo, 1, true) then names[#names + 1] = k end
	end
	table.sort(names)
	local chunk, shown = {}, 0
	for i = 1, #names do
		chunk[#chunk + 1] = names[i]
		shown = shown + 1
		if #chunk == 12 or i == #names or (limit and shown >= limit) then
			say("GLOBALS(" .. needle .. ", " .. i .. "/" .. #names .. ") " .. table.concat(chunk, ","))
			chunk = {}
			if limit and shown >= limit then break end
		end
	end
	say("GLOBALS done " .. #names)
end

local MAIL_NAMES = {
	"MailFrame", "SendMailFrame", "SendMailNameEditBox", "SendMailSubjectEditBox",
	"SendMailBodyEditBox", "SendMailMailButton", "SendMailCancelButton",
	"SendMailAttachment1", "SendMailFrameLockSendMail", "MailFrameTab1", "MailFrameTab2",
	"InboxFrame", "OpenMailFrame",
}

local function enabledOf(name)
	local o = _G[name]
	if not isWidget(o) then return name .. "=absent" end
	return name .. ".IsEnabled=" .. S(val(o.IsEnabled, o))
		.. " IsShown=" .. S(val(o.IsShown, o))
		.. " IsVisible=" .. S(val(o.IsVisible, o))
		.. " alpha=" .. S(val(o.GetAlpha, o))
end

local function stateDump()
	local ok, x, y = pcall(GetCursorPosition)
	say("cursorUI=" .. S(x) .. "," .. S(y))
	local f = GetMouseFocus and GetMouseFocus() or nil
	say("mousefocus=" .. nameOf(f) .. " isWidget=" .. tostring(isWidget(f)))
	say("UIParent es=" .. S(val(function() return UIParent:GetEffectiveScale() end))
		.. " w=" .. S(val(function() return UIParent:GetWidth() end))
		.. " h=" .. S(val(function() return UIParent:GetHeight() end))
		.. " effw=" .. S(val(function() return UIParent:GetRight() - UIParent:GetLeft() end)))
	say("GetPhysicalScreenSize=" .. S(val(GetPhysicalScreenSize)))
	say("MailFrame visible=" .. S(val(function() return MailFrame:IsVisible() end))
		.. " SendMailFrame visible=" .. S(val(function() return SendMailFrame:IsVisible() end))
		.. " name=" .. S(val(function() return SendMailNameEditBox:GetText() end)))
	say(enabledOf("SendMailMailButton"))
	say("CanSend=" .. S(val(SendMailFrame_CanSend)))
	say("nameText=" .. S(val(function() return SendMailNameEditBox:GetText() end))
		.. " subj=" .. S(val(function() return SendMailSubjectEditBox:GetText() end)))
	say("attach1=" .. S(val(GetSendMailItem, 1)) .. " link=" .. S(val(GetSendMailItemLink, 1))
		.. " hasAny=" .. S(val(HasSendMailItem)))
	say("cursorInfo=" .. S(val(GetCursorInfo)) .. " cursorItem=" .. S(val(function() return GetCursorInfo() == "item" end)))
	for _, n in ipairs({ "MailFrame", "SendMailFrame", "SendMailNameEditBox", "SendMailSubjectEditBox",
		"SendMailBodyEditBox", "SendMailMailButton", "SendMailCancelButton", "SendMailAttachment1",
		"SendMailFrameLockSendMail", "MailFrameTab1", "MailFrameTab2" }) do
		local o = _G[n]
		if o ~= nil then say("RECT " .. rectOf(o)) end
	end
end

local function setTo(recipient)
	local eb = _G.SendMailNameEditBox
	if not isWidget(eb) then say("setto: no SendMailNameEditBox") return end
	local ok, err = pcall(function() eb:SetText(recipient) end)
	say("setto SetText(" .. recipient .. ") ok=" .. tostring(ok) .. " err=" .. S(err))
	local fired = {}
	local hs
	do
		local gok, gv = pcall(function() return eb:GetScript("OnTextChanged") end)
		if gok then hs = gv end
	end
	if type(hs) == "function" then
		local ok2, err2 = pcall(hs, eb, true)
		fired[#fired + 1] = "OnTextChanged:" .. tostring(ok2) .. (ok2 and "" or ("/" .. S(err2)))
	else
		fired[#fired + 1] = "OnTextChanged:absent"
	end
	for _, fn in ipairs({ "SendMailFrame_Update", "SendMailFrame_EnableSendMailButton",
		"SendMailFrame_CanSend", "SetSendMailShowing" }) do
		if type(_G[fn]) == "function" then
			local o, e = pcall(_G[fn])
			fired[#fired + 1] = fn .. ":" .. tostring(o) .. (o and "" or ("/" .. S(e)))
		end
	end
	say("setto fired: " .. table.concat(fired, " "))
	say("after setto: " .. enabledOf("SendMailMailButton")
		.. " nameText=" .. S(val(function() return eb:GetText() end)))
end

local function attach(bag, slot)
	local ok, err = gcall("C_Container.PickupContainerItem", bag, slot)
	say("pickup " .. bag .. "," .. slot .. " ok=" .. tostring(ok) .. " err=" .. S(err))
	say("cursorInfo=" .. S(val(GetCursorInfo)))
	local ok2, err2 = gcall("ClickSendMailItemButton", 1)
	say("ClickSendMailItemButton(1) ok=" .. tostring(ok2) .. " err=" .. S(err2))
	say("sendMailItem1=" .. S(val(GetSendMailItem, 1)) .. " link=" .. S(val(GetSendMailItemLink, 1)))
end

-- container access: C_Container first, legacy globals as the fallback
local lastFound

local function num(fn, ...)
	if type(fn) ~= "function" then return nil end
	local ok, v = pcall(fn, ...)
	if ok and type(v) == "number" then return v end
	return nil
end

local function containerFns()
	local cc = _G.C_Container
	if type(cc) == "table" then
		return cc.GetContainerNumSlots or _G.GetContainerNumSlots,
			cc.GetContainerItemID or _G.GetContainerItemID,
			cc.PickupContainerItem or _G.PickupContainerItem
	end
	return _G.GetContainerNumSlots, _G.GetContainerItemID, _G.PickupContainerItem
end

local function findItem(entry)
	entry = tonumber(entry)
	local gcns, gcid = containerFns()
	say("find: C_Container=" .. S(type(_G.C_Container)) .. " gcns=" .. S(type(gcns)) .. " gcid=" .. S(type(gcid))
		.. " legacyPickup=" .. S(type(_G.PickupContainerItem)))
	for b = 0, 12 do
		local ns = num(gcns, b) or 0
		local lst = {}
		for s = 1, ns do
			local id = num(gcid, b, s)
			if id then lst[#lst + 1] = s .. ":" .. id end
			if id == entry then
				lastFound = { b, s }
				say("FOUND entry " .. entry .. " at bag " .. b .. " slot " .. s)
			end
		end
		if ns > 0 then
			say("bag " .. b .. " slots=" .. ns .. " items: " .. table.concat(lst, " "))
		end
	end
	if not lastFound then say("find: entry " .. tostring(entry) .. " not in containers 0-12") end
	return lastFound
end

local function prep(recipient)
	local gcns, gcid, gpick = containerFns()
	if not lastFound then
		say("prep: no item located yet - run /wth mail find <entry>")
		return
	end
	local b, s = lastFound[1], lastFound[2]
	local ok, err = gcall("C_Container.PickupContainerItem", b, s)
	say("prep pickup(" .. b .. "," .. s .. ") ccontainer=" .. tostring(ok) .. " err=" .. S(err))
	if not ok then
		local ok2, err2 = gcall("PickupContainerItem", b, s)
		say("prep pickup legacy=" .. tostring(ok2) .. " err=" .. S(err2))
	end
	say("prep cursorInfo=" .. S(val(GetCursorInfo)))
	local ok3, err3 = gcall("ClickSendMailItemButton", 1)
	say("prep attach ok=" .. tostring(ok3) .. " err=" .. S(err3))
	say("prep attach1=" .. S(val(GetSendMailItem, 1)) .. " link=" .. S(val(GetSendMailItemLink, 1)))
	if recipient and recipient ~= "" then setTo(recipient) end
end

local function keyTest()
	local ok, err = gcall("SetBinding", "F10", "TOGGLESPELLBOOK")
	say("keytest SetBinding F10 TOGGLESPELLBOOK ok=" .. tostring(ok) .. " err=" .. S(err))
	say("keytest GetBindingAction F10=" .. S(select(2, gcall("GetBindingAction", "F10")))
		.. " F9=" .. S(select(2, gcall("GetBindingAction", "F9"))))
end

local function doSend(name, subj, body)
	local ok, err = gcall("SendMail", name, subj, body)
	say("SendMail(" .. S(name) .. "," .. S(subj) .. ") ok=" .. tostring(ok) .. " err=" .. S(err))
end

local function callSendMailFrame()
	local ok, err = gcall("SendMailFrame_SendMail")
	say("SendMailFrame_SendMail() ok=" .. tostring(ok) .. " err=" .. S(err))
end

local function clickMail()
	local b = _G.SendMailMailButton
	if not isWidget(b) then say("clickmail: absent") return end
	local h = val(function() return b:GetScript("OnClick") end)
	say("SendMailMailButton OnClick=" .. S(type(h)))
	if type(h) == "function" then
		local ok, err = pcall(h, b, "LeftButton", false)
		say("OnClick(b,LeftButton,false) ok=" .. tostring(ok) .. " err=" .. S(err))
	end
	local ok2, err2 = gcall("SendMailMailButton_OnClick", b, "LeftButton", false)
	say("SendMailMailButton_OnClick ok=" .. tostring(ok2) .. " err=" .. S(err2))
end

local function showMail()
	local tries = {}
	for _, fn in ipairs({ "SetSendMailShowing", "MailFrame_Show", "MailFrame_RefreshInbox" }) do
		if type(_G[fn]) == "function" then
			local o, e = pcall(_G[fn], true)
			tries[#tries + 1] = fn .. ":" .. tostring(o) .. (o and "" or ("/" .. S(e)))
		end
	end
	if type(ShowUIPanel) == "function" then
		local o, e = pcall(ShowUIPanel, _G.MailFrame)
		tries[#tries + 1] = "ShowUIPanel:" .. tostring(o) .. (o and "" or ("/" .. S(e)))
	end
	say("showmail " .. table.concat(tries, " "))
	say("MailFrame visible=" .. S(val(function() return MailFrame:IsVisible() end))
		.. " SendMailFrame visible=" .. S(val(function() return SendMailFrame:IsVisible() end)))
end

local function doMacro(recipient, bag, slot)
	recipient = (recipient and recipient ~= "" and recipient) or "Havoctest"
	bag = tonumber(bag) or (lastFound and lastFound[1]) or 0
	slot = tonumber(slot) or (lastFound and lastFound[2]) or 36
	local body = '/run local p=(C_Container and C_Container.PickupContainerItem) or PickupContainerItem p('
		.. bag .. ',' .. slot .. ') ClickSendMailItemButton(1) print("WBM",tostring(GetSendMailItem(1))) SendMail("' .. recipient .. '","wbtest","x")'
	say("macro body: " .. body)
	local _, idx = gcall("GetMacroIndexByName", "wbmailsend")
	say("existing idx=" .. S(idx))
	local idx2
	if type(idx) == "number" and idx > 0 then
		local okE, errE = gcall("EditMacro", idx, "wbmailsend", 134331, body, true)
		say("EditMacro(" .. idx .. ") ok=" .. tostring(okE) .. " err=" .. S(errE))
		idx2 = idx
	else
		local okC, v = gcall("CreateMacro", "wbmailsend", 134331, body, true)
		say("CreateMacro ok=" .. tostring(okC) .. " idx=" .. S(v))
		idx2 = tonumber(v)
	end
	local ok2, err2 = gcall("SetBinding", "F9", "MACRO " .. S(idx2))
	say("SetBinding F9 MACRO " .. S(idx2) .. " ok=" .. tostring(ok2) .. " err=" .. S(err2))
	say("GetBindingAction F9=" .. S(select(2, gcall("GetBindingAction", "F9"))))
	say("GetMacroBody=" .. S(select(2, gcall("GetMacroBody", idx2 or 1))))
	local ok3, err3 = gcall("RunMacro", "wbmailsend")
	say("RunMacro (from addon) ok=" .. tostring(ok3) .. " err=" .. S(err3))
end

-- tooltip trace: polls what the client thinks is under the hardware cursor, so a
-- host-side cursor sweep leaves a map of world objects (named hover tooltips) in
-- the accumulator - no per-sample round trip.
local traceFrame, traceOn, lastKey

local function tipText()
	local t = _G.GameTooltip
	if not isWidget(t) then return nil end
	if val(function() return t:IsVisible() end) ~= true then return nil end
	local parts = {}
	for i = 1, 3 do
		local fs = _G["GameTooltipTextLeft" .. i]
		if fs ~= nil then
			local s = val(function() return fs:GetText() end)
			if type(s) == "string" and s ~= "" then parts[#parts + 1] = s end
		end
	end
	if #parts == 0 then return nil end
	return table.concat(parts, "|")
end

local function traceStart()
	if traceFrame then traceOn = true; return end
	traceFrame = CreateFrame("Frame")
	local acc = 0
	traceFrame:SetScript("OnUpdate", function(_, el)
		acc = acc + el
		if acc < 0.25 then return end
		acc = 0
		if not traceOn then return end
		local tip = tipText()
		local x, y = GetCursorPosition()
		local vis = val(function() return MailFrame:IsVisible() end)
		local foc = nameOf(GetMouseFocus and GetMouseFocus() or nil)
		local key = tostring(tip) .. "/" .. tostring(vis) .. "/" .. tostring(foc)
		if key ~= lastKey then
			lastKey = key
			say("TRACE " .. S(string.format("%.0f", x or -1)) .. "," .. S(string.format("%.0f", y or -1))
				.. " mail=" .. tostring(vis) .. " focus=" .. foc .. " tip=" .. tostring(tip))
		end
	end)
	traceOn = true
end

local function traceStop()
	traceOn = false
end

local function handler(rest)
	rest = rest or ""
	local sub, a1, a2, a3 = string.match(rest, "^(%S*)%s*(%S*)%s*(%S*)%s*(.*)$")
	sub = sub or ""
	a1 = a1 or ""
	a2 = a2 or ""
	a3 = a3 or ""
	if sub == "clear" then
		out = {}
		say("cleared")
	elseif sub == "cursor" or sub == "" then
		local ok, x, y = pcall(GetCursorPosition)
		say("cursorUI=" .. S(x) .. "," .. S(y))
		local f = GetMouseFocus and GetMouseFocus() or nil
		say("mousefocus=" .. nameOf(f) .. " isWidget=" .. tostring(isWidget(f)))
		say("UIParent es=" .. S(val(function() return UIParent:GetEffectiveScale() end))
			.. " w=" .. S(val(function() return UIParent:GetWidth() end))
			.. " h=" .. S(val(function() return UIParent:GetHeight() end)))
		say("physicalScreen=" .. S(val(GetPhysicalScreenSize)))
	elseif sub == "globals" then
		globalsList(a1 ~= "" and a1 or "mail", tonumber(a2))
	elseif sub == "rect" then
		for name in string.gmatch(rest, "(%S+)") do
			if name ~= "rect" then say("RECT " .. rectOf(_G[name])) end
		end
	elseif sub == "state" then
		stateDump()
	elseif sub == "setto" then
		setTo(a1)
	elseif sub == "attach" then
		attach(tonumber(a1) or 0, tonumber(a2) or 0)
	elseif sub == "send" then
		doSend(a1 ~= "" and a1 or "Havoctest", a2 ~= "" and a2 or "wbtest", a3 ~= "" and a3 or "x")
	elseif sub == "sendmail" then
		callSendMailFrame()
	elseif sub == "clickmail" then
		clickMail()
	elseif sub == "showmail" then
		showMail()
	elseif sub == "macro" then
		doMacro(a1, a2, a3)
	elseif sub == "find" then
		findItem(a1)
	elseif sub == "prep" then
		prep(a1)
	elseif sub == "keytest" then
		keyTest()
	elseif sub == "trace" then
		if a1 == "on" then traceStart(); say("trace on")
		elseif a1 == "off" then traceStop(); say("trace off")
		else say("trace on|off") end
	elseif sub == "hidemail" then
		local r = {}
		for _, fn in ipairs({ "HideUIPanel", "CloseMail", "MailFrame_Hide" }) do
			if type(_G[fn]) == "function" then
				local o, e = pcall(_G[fn], _G.MailFrame)
				r[#r + 1] = fn .. ":" .. tostring(o) .. (o and "" or ("/" .. S(e)))
			end
		end
		say("hidemail " .. table.concat(r, " ")
			.. " visible=" .. S(val(function() return MailFrame:IsVisible() end)))
	elseif sub == "sv" then
		say("accumulated " .. #out .. " line(s)")
	else
		say("usage: /wth mail clear|cursor|globals <needle> [n]|rect <Name...>|state|setto <name>|attach <bag> <slot>|sendmail|clickmail|send <name> <subj> <body>|showmail|macro [name] [bag] [slot]|sv")
	end
end

WTH.RegisterCommand("mail", "warbound-mail probe (geometry/enable/send)", handler)

-- Runs AFTER Core's PLAYER_LOGOUT (handlers fire in insertion order), so it can
-- add a field to the table Core just built; the client writes SavedVariables
-- from the live global after the handler returns.
WTH.AddHandler("PLAYER_LOGOUT", function()
	if type(WowTestHarnessDB) == "table" then
		WowTestHarnessDB.mailprobe = table.concat(out, "\n")
	end
end)

WTH.Print("[WBMail] module loaded (v2)")
