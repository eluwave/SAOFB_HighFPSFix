-- HighFPSFix 2.0-beta.1 for Fatal Bullet 1.9.0 (Windows UE4SS)
local referenceFPS = 30
local window = 10 / referenceFPS
local prefix = "/Game/Product/Character/Human/Common/Command/CMD_Human_Weapon"
local function log(s) print("[HighFPSFix] " .. s .. "\n") end
if not LoopInGameThreadAfterFrames or EngineTickAvailable == false or not os or not os.clock then
    log("Inactive: requires UE4SS EngineTick, frame loops and Windows os.clock")
    return
end

-- Keep only timestamps. Never hold a UObject reference across frames or map loads.
local times, first, last = {}, 1, 0
local previous, applied, status = nil, nil, ""
local function report(s)
    if status ~= s then log(s); status = s end
end
local function find(s)
    local obj = StaticFindObject(prefix .. s .. ".CMD_Human_Weapon" .. s)
    if obj and obj:IsValid() then return obj end
end
local retry, refresh = 0, 0
local function updateSwap(now)
    if previous and (now < previous or now - previous > 0.125) then
        times, first, last = {}, 1, 0
    end
    previous = now
    last = last + 1
    times[last] = now
    local cutoff = now - window
    if times[first] > cutoff and first == 1 then
        if last > 512 then error("clock or frame callback cadence unsupported") end
        return
    end
    -- Nearest sample to one hold interval ago, even across a frame-rate change.
    while first < last and (times[first] + times[first+1]) * 0.5 <= cutoff do
        times[first] = nil
        first = first + 1
    end
    -- The game indexes before its 60-entry input history on longer scans.
    local hold = math.min(last - first, 60)
    if hold < 2 then return end
    if now < retry or (applied == hold and now < refresh) then return end
    refresh = now + 0.25
    local tap, disarm = find("Change"), find("Disarm")
    if not tap or not disarm then
        retry = now + 0.25
        report("Waiting for both command assets")
        return
    end
    local a, b = tap.m_button_keep_frame, disarm.m_button_keep_frame
    -- WeaponsPack_99_P changes only Disarm (10 -> 12). Allow each asset
    -- to reload independently, but never accept an arbitrary starting pair.
    local tapKnown = a == 9 or (applied and a == applied-1)
    local holdKnown = b == 10 or b == 12 or (applied and b == applied)
    if not tapKnown or not holdKnown then
        error(("Unexpected thresholds %s/%s. Disable other swap mods and restart."):format(tostring(a), tostring(b)))
    end
    if not applied then
        log(("Loaded tap=%d hold=%d%s"):format(a,b,b==12 and " (WeaponsPack-compatible)" or ""))
    end
    if a ~= hold-1 or b ~= hold then
        tap.m_button_keep_frame = hold-1
        disarm.m_button_keep_frame = hold
        if tap.m_button_keep_frame ~= hold-1 or disarm.m_button_keep_frame ~= hold then
            tap.m_button_keep_frame, disarm.m_button_keep_frame = a, b
            error("Threshold readback failed")
        end
    end
    applied = hold
    report("Swap timing active")
end

-- Only scalar metadata survives a tick. The shotgun keeps its original
-- closing time. The three sniper events move both ends of a one-frame window.
local actions = {}
local function profile(label, folder, suffix, frame, span, destination)
    local name = "ACT_AF1_" .. folder .. "_WG1_FireAdditive" .. suffix
    local path = "/Game/Product/Character/Human/Common/Action/" .. folder .. "/" .. name .. "." .. name
    actions[path] = {
        label=label, path=path, frame=frame, span=span, destination=destination,
        start=frame/30, finish=(frame+span)/30, fixedEnd=destination==43,
        pending=true, attempts=0, shift=0
    }
end
profile("Calm Hound", "WSR", "_WSR06", 4, 1, 42)
profile("Sangfroid", "WSR", "_WSR04", 8, 1, 42)
profile("Shared sniper", "WSR", "", 15, 1, 42)
profile("Honeycomb / Impact Wind", "WSG", "", 1, 21, 43)

local function near(a,b) return type(a)=="number" and math.abs(a-b)<0.00001 end
local function valid(obj) return obj and obj:IsValid() end
local function objectPath(obj) return obj:GetFullName():match("^%S+ (.+)$") end

-- A miss can be expensive. Probe once at startup and wake just the matching
-- profile on creation. Never access a newly constructed event in this callback.
local hooked, why = pcall(NotifyOnNewObject, "/Script/VOS_Product.VGActionAsset", function(obj)
    local p = actions[objectPath(obj)]
    if p then p.pending, p.attempts = true, 0 end
end)
if not hooked or why==false then
    log("Action notifications unavailable. Late loads may be missed: " .. tostring(why))
end

local function resolve(p)
    local asset = StaticFindObject(p.path)
    if not valid(asset) then
        p.pending = false
        return
    end
    if objectPath(asset)~=p.path or asset.action_id~=301 or asset.layer_index~=2 then return end
    local found
    asset.action_events:ForEach(function(_,param)
        local e=param:get()
        if valid(e) and not e.is_invalidate and e.start_frame==p.frame and e.num_frames==p.span then
            local state=e.notify_state
            if valid(state) and state.action_id==p.destination and
                (not p.fixedEnd or (state.early_frame==6 and near(state.early_time,0.2))) then
                assert(not found,"duplicate action branch")
                found=e
            end
        end
    end)
    return found
end

local function closingTime(p,shift)
    return p.finish + (p.fixedEnd and 0 or shift)
end
local function apply(p,shift)
    local e=resolve(p)
    if not e then
        p.active=false
        p.attempts=p.attempts+1
        if p.pending and p.attempts>=6 then
            p.pending=false
            log(p.label .. " skipped: no matching loaded branch")
        end
        return
    end
    local a,b=e.start_time,e.end_time
    local stock=near(a,p.start) and near(b,p.finish)
    assert(stock or (near(a,p.start+p.shift) and near(b,closingTime(p,p.shift))),"foreign action timing")
    local start,finish=p.start+shift,closingTime(p,shift)
    if not near(a,start) or not near(b,finish) then
        local ok=pcall(function()
            e.start_time=start
            if not p.fixedEnd then e.end_time=finish end
            assert(near(e.start_time,start) and near(e.end_time,finish))
        end)
        if not ok then
            e.start_time=a
            if not p.fixedEnd then e.end_time=b end
            error("timing readback failed, attempted rollback")
        end
    end
    if p.pending then log(p.label .. " timing active") end
    p.active,p.pending,p.attempts,p.shift=true,false,0,shift
end

local start,prev,count=nil,nil,0
local function updateActions(now)
    if not start or now<prev or now-prev>0.125 then start,count=now,0 else count=count+1 end
    prev=now
    if now-start<0.5 then return end
    local fps=count/(now-start)
    start,count=now,0
    local shift=4/referenceFPS-4/math.max(referenceFPS,math.min(240,fps))
    if shift<0.001 then shift=0 end
    for _,p in pairs(actions) do
        local changed=p.active and (math.abs(shift-p.shift)>=0.002 or (shift==0 and p.shift~=0))
        if not p.stopped and (p.pending or changed) then
            local ok,err=pcall(apply,p,shift)
            if not ok then
                p.stopped=true
                log(p.label .. " stopped: " .. tostring(err))
            end
        end
    end
end

-- Keep independent sampling windows, with one game-thread callback.
local swapStopped=false
LoopInGameThreadAfterFrames(1,function()
    local now=os.clock()
    if not swapStopped then
        local ok,err=pcall(updateSwap,now)
        if not ok then
            swapStopped=true
            log("Stopped swap correction: "..tostring(err))
        end
    end
    updateActions(now)
end)
log("v2.0-beta.1 loaded, automatic swap and action timing enabled")
